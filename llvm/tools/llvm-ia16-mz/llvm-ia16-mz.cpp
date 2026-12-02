//===-- llvm-ia16-mz.cpp - IA-16 DOS executable packer ------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Packs a statically linked IA-16 ELF32 image as a DOS .COM or MZ executable.
// MZ loader fixups are reconstructed from retained R_386_SEG16 relocations
// (link with --emit-relocs). Other SEGELF relocations must already be resolved
// by the linker.
//
//===----------------------------------------------------------------------===//

#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/Object/ELFObjectFile.h"
#include "llvm/Object/ObjectFile.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/Endian.h"
#include "llvm/Support/FileOutputBuffer.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/WithColor.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <tuple>
#include <vector>

using namespace llvm;
using namespace llvm::object;

namespace {

enum class OutputKind { COM, MZ };

cl::opt<std::string> InputFilename(cl::Positional, cl::Required,
                                   cl::desc("<linked IA-16 ELF>"));
cl::opt<std::string> OutputFilename("o", cl::Required,
                                    cl::desc("Output executable"));
cl::opt<OutputKind>
    Format("format", cl::Required, cl::desc("DOS output format"),
           cl::values(clEnumValN(OutputKind::COM, "com", "DOS .COM image"),
                      clEnumValN(OutputKind::MZ, "mz", "DOS MZ executable")));
cl::opt<unsigned> InitialSS(
    "ss", cl::init(0),
    cl::desc("Initial MZ SS, relative to the load module (default: 0)"));
cl::opt<unsigned> InitialSP("sp", cl::init(0xfffe),
                            cl::desc("Initial MZ SP (default: 0xfffe)"));
cl::opt<unsigned> COMStackSize(
    "com-stack-size", cl::init(4096),
    cl::desc("Stack space reserved above a COM image (default: 4096 bytes)"));
cl::opt<unsigned> MinAlloc(
    "min-alloc", cl::init(0),
    cl::desc("Minimum extra MZ allocation in paragraphs (default: 0)"));
cl::opt<unsigned> MaxAlloc(
    "max-alloc", cl::init(0xffff),
    cl::desc("Maximum extra MZ allocation in paragraphs (default: 65535)"));

struct ImageSection {
  SectionRef Section;
  uint64_t Address;
  uint64_t Size;
  bool IsBSS;
};

struct DOSRelocation {
  uint16_t Offset;
  uint16_t Segment;
};

[[noreturn]] void fail(const Twine &Message) {
  WithColor::error(errs(), "llvm-ia16-mz") << Message << '\n';
  exit(1);
}

template <typename T> T unwrap(Expected<T> Value, const Twine &Context) {
  if (!Value)
    fail(Context + ": " + toString(Value.takeError()));
  return std::move(*Value);
}

static void set16(MutableArrayRef<char> Bytes, size_t Offset, uint16_t Value) {
  support::endian::write16le(Bytes.data() + Offset, Value);
}

static uint16_t checked16(uint64_t Value, StringRef What) {
  if (Value > std::numeric_limits<uint16_t>::max())
    fail(What + " does not fit in 16 bits");
  return static_cast<uint16_t>(Value);
}

static void writeOutput(ArrayRef<char> Bytes) {
  Expected<std::unique_ptr<FileOutputBuffer>> BufferOrErr =
      FileOutputBuffer::create(OutputFilename, Bytes.size());
  if (!BufferOrErr)
    fail("cannot create output: " + toString(BufferOrErr.takeError()));
  std::unique_ptr<FileOutputBuffer> Buffer = std::move(*BufferOrErr);
  std::memcpy(Buffer->getBufferStart(), Bytes.data(), Bytes.size());
  if (Error E = Buffer->commit())
    fail("cannot write output: " + toString(std::move(E)));
}

static bool isAllocSection(SectionRef Section) {
  return (ELFSectionRef(Section).getFlags() & ELF::SHF_ALLOC) != 0;
}

static std::vector<ImageSection> collectImageSections(const ObjectFile &Obj) {
  std::vector<ImageSection> Sections;
  for (SectionRef Section : Obj.sections()) {
    if (!isAllocSection(Section) || Section.getSize() == 0)
      continue;
    Sections.push_back(
        {Section, Section.getAddress(), Section.getSize(), Section.isBSS()});
  }
  if (Sections.empty())
    fail("input has no non-empty SHF_ALLOC sections");
  llvm::sort(Sections, [](const ImageSection &L, const ImageSection &R) {
    return L.Address < R.Address;
  });
  for (size_t I = 1; I != Sections.size(); ++I)
    if (Sections[I - 1].Address + Sections[I - 1].Size > Sections[I].Address)
      fail("overlapping allocated ELF sections are unsupported");
  return Sections;
}

static std::optional<uint64_t> findSymbolAddress(const ObjectFile &Obj,
                                                 StringRef Name) {
  for (SymbolRef Symbol : Obj.symbols()) {
    if (unwrap(Symbol.getName(), "cannot read ELF symbol name") != Name)
      continue;
    return unwrap(Symbol.getAddress(), "cannot read ELF symbol address");
  }
  return std::nullopt;
}

static void checkObjectSizes(const ObjectFile &Obj) {
  SmallVector<StringRef, 4> HugeObjects;
  for (SectionRef Section : Obj.sections()) {
    if (unwrap(Section.getName(), "cannot read ELF section name") !=
        ".note.ia16.abi")
      continue;
    StringRef Notes = unwrap(Section.getContents(), "cannot read IA-16 notes");
    while (!Notes.empty()) {
      if (Notes.size() < 12)
        fail("truncated IA-16 ABI note");
      uint64_t NameSize = support::endian::read32le(Notes.data());
      uint64_t DescSize = support::endian::read32le(Notes.data() + 4);
      uint32_t Type = support::endian::read32le(Notes.data() + 8);
      uint64_t DescOffset = 12 + alignTo(NameSize, uint64_t(4));
      uint64_t End = DescOffset + alignTo(DescSize, uint64_t(4));
      if (End > Notes.size())
        fail("truncated IA-16 ABI note payload");
      if (Type == 4 && Notes.substr(12, NameSize) == StringRef("IA16\0", 5)) {
        StringRef Desc = Notes.substr(DescOffset, DescSize);
        if (Desc.empty() || Desc.back() != '\0')
          fail("invalid IA-16 huge-object note");
        Desc = Desc.drop_back();
        if (!Desc.consume_front("IA16-HUGE:") || Desc.empty() ||
            Desc.contains('\0'))
          fail("invalid IA-16 huge-object identity");
        HugeObjects.push_back(Desc);
      }
      Notes = Notes.drop_front(End);
    }
  }
  for (SymbolRef Symbol : Obj.symbols()) {
    ELFSymbolRef ELFSymbol(Symbol);
    if (ELFSymbol.getELFType() != ELF::STT_OBJECT ||
        ELFSymbol.getSize() <= 0xffff)
      continue;
    StringRef Name = unwrap(Symbol.getName(), "cannot read ELF symbol name");
    if (llvm::is_contained(HugeObjects, Name)) {
      uint64_t Address =
          unwrap(Symbol.getAddress(), "cannot read ELF symbol address");
      if (Address > 0x100000 || ELFSymbol.getSize() > 0x100000 - Address)
        fail(Twine("IA-16 huge object '") + Name +
             "' exceeds the real-mode address space");
      continue;
    }
    fail(Twine("IA-16 object '") + Name + "' is " + Twine(ELFSymbol.getSize()) +
         " bytes; non-huge objects may not exceed 65535 bytes");
  }
}

static SmallVector<char, 0> buildLoadImage(ArrayRef<ImageSection> Sections,
                                           uint64_t ImageBase,
                                           uint64_t FileEnd) {
  if (FileEnd < ImageBase || FileEnd - ImageBase > UINT32_MAX)
    fail("linked load image is too large");
  SmallVector<char, 0> Image(FileEnd - ImageBase, 0);
  for (const ImageSection &IS : Sections) {
    if (IS.IsBSS)
      continue;
    StringRef Contents =
        unwrap(IS.Section.getContents(), "cannot read section");
    if (Contents.size() != IS.Size)
      fail("ELF section contents do not match its declared size");
    std::memcpy(Image.data() + IS.Address - ImageBase, Contents.data(),
                Contents.size());
  }
  return Image;
}

static std::vector<DOSRelocation>
collectMZRelocations(const ObjectFile &Obj, uint64_t ImageBase,
                     uint64_t MemoryEnd, bool RequireInitialized = false) {
  std::vector<DOSRelocation> Result;
  bool IsRelocatable = cast<ELFObjectFileBase>(Obj).getEType() == ELF::ET_REL;
  for (SectionRef RelocationSection : Obj.sections()) {
    Expected<section_iterator> RelocatedOrErr =
        RelocationSection.getRelocatedSection();
    if (!RelocatedOrErr)
      fail("invalid ELF relocation section: " +
           toString(RelocatedOrErr.takeError()));
    if (*RelocatedOrErr == Obj.section_end())
      continue;
    SectionRef Section = **RelocatedOrErr;
    if (!isAllocSection(Section))
      continue;
    for (RelocationRef Relocation : RelocationSection.relocations()) {
      const uint64_t Type = Relocation.getType();
      if (Type != ELF::R_386_SEG16 && Type != ELF::R_386_CODESEG16 &&
          Type != ELF::R_386_FAR32 && Type != ELF::R_386_HUGE32)
        continue;
      uint64_t Address = Relocation.getOffset();
      if (Type == ELF::R_386_FAR32 || Type == ELF::R_386_HUGE32)
        Address += 2; // The segment half of the relocated pointer.
      if (IsRelocatable)
        Address += Section.getAddress();
      if (Address < ImageBase || Address + 2 > MemoryEnd)
        fail("R_386_SEG16 relocation lies outside the load image");
      if (RequireInitialized &&
          (Section.isBSS() || Address < Section.getAddress() ||
           Address + 2 > Section.getAddress() + Section.getSize()))
        fail("MZ loader relocation must target an initialized two-byte field");
      uint64_t LinearOffset = Address - ImageBase;
      Result.push_back({static_cast<uint16_t>(LinearOffset & 0xf),
                        checked16(LinearOffset >> 4, "MZ relocation segment")});
    }
  }
  llvm::sort(Result, [](const DOSRelocation &L, const DOSRelocation &R) {
    return std::tie(L.Segment, L.Offset) < std::tie(R.Segment, R.Offset);
  });
  Result.erase(std::unique(Result.begin(), Result.end(),
                           [](const DOSRelocation &L, const DOSRelocation &R) {
                             return L.Offset == R.Offset &&
                                    L.Segment == R.Segment;
                           }),
               Result.end());
  return Result;
}

static void packCOM(const ObjectFile &Obj, ArrayRef<ImageSection> Sections,
                    uint64_t Entry) {
  constexpr uint64_t COMOrigin = 0x100;
  constexpr uint64_t SegmentSize = 0x10000;
  if (InitialSS.getNumOccurrences() || InitialSP.getNumOccurrences() ||
      MinAlloc.getNumOccurrences() || MaxAlloc.getNumOccurrences())
    fail("MZ allocation and stack options are invalid for .COM output");
  if (COMStackSize < 4 || COMStackSize > SegmentSize - COMOrigin ||
      (COMStackSize & 1))
    fail(".COM stack size must be an even number of bytes from 4 to 65280");
  uint64_t FileEnd = COMOrigin;
  uint64_t MemoryEnd = COMOrigin;
  bool HasExecutableEntry = false;
  for (const ImageSection &IS : Sections) {
    if (IS.Address < COMOrigin)
      fail(".COM allocated sections must start at or above PSP offset 0x100");
    MemoryEnd = std::max(MemoryEnd, IS.Address + IS.Size);
    if (!IS.IsBSS && IS.Address == COMOrigin &&
        (ELFSectionRef(IS.Section).getFlags() & ELF::SHF_EXECINSTR))
      HasExecutableEntry = true;
    if (!IS.IsBSS)
      FileEnd = std::max(FileEnd, IS.Address + IS.Size);
  }
  if (Entry != COMOrigin)
    fail(".COM entry point must be 0x100");
  if (!HasExecutableEntry)
    fail(".COM entry point must name executable bytes at 0x100");
  if (MemoryEnd > SegmentSize)
    fail(".COM load image and BSS exceed the 65280-byte limit");
  if (MemoryEnd > SegmentSize - COMStackSize)
    fail(".COM load image and BSS leave insufficient stack space");
  if (!collectMZRelocations(Obj, COMOrigin, MemoryEnd).empty())
    fail(".COM output cannot contain segment loader relocations");
  writeOutput(buildLoadImage(Sections, COMOrigin, FileEnd));
}

static void packMZ(const ObjectFile &Obj, ArrayRef<ImageSection> Sections,
                   uint64_t Entry) {
  if (COMStackSize.getNumOccurrences())
    fail("--com-stack-size is invalid for MZ output");
  uint64_t ImageBase = Sections.front().Address;
  if (ImageBase & 0xf)
    fail("MZ load image base must be paragraph aligned");

  uint64_t MemoryEnd = ImageBase;
  uint64_t FileEnd = ImageBase;
  for (const ImageSection &IS : Sections) {
    MemoryEnd = std::max(MemoryEnd, IS.Address + IS.Size);
    if (!IS.IsBSS)
      FileEnd = std::max(FileEnd, IS.Address + IS.Size);
  }
  if (Entry < ImageBase || Entry >= MemoryEnd)
    fail("ELF entry point lies outside the load image");
  auto EntrySection = llvm::find_if(Sections, [&](const ImageSection &IS) {
    return !IS.IsBSS && Entry >= IS.Address && Entry < IS.Address + IS.Size &&
           (ELFSectionRef(IS.Section).getFlags() & ELF::SHF_EXECINSTR);
  });
  if (EntrySection == Sections.end())
    fail("MZ entry point must name executable initialized bytes");
  // Keep the same 64 KiB IP window as code-address relocations. Normalizing
  // Entry itself can make backward near calls wrap when code precedes it.
  uint64_t CodeBase = EntrySection->Address & ~uint64_t(15);
  if (CodeBase < ImageBase)
    fail("MZ entry code segment begins below the load image");
  uint16_t EntryCS = checked16((CodeBase - ImageBase) >> 4, "entry CS");
  uint16_t EntryIP = checked16(Entry - CodeBase, "entry IP");
  if (MemoryEnd - ImageBase > 0x100000)
    fail("MZ load image and BSS exceed real-mode address space");

  uint16_t SS = checked16(InitialSS, "initial SS");
  uint16_t SP = checked16(InitialSP, "initial SP");
  bool StackFromSymbols = false;
  if (!InitialSS.getNumOccurrences() && !InitialSP.getNumOccurrences()) {
    std::optional<uint64_t> StackBottom =
        findSymbolAddress(Obj, "__ia16_stack_bottom");
    std::optional<uint64_t> StackTop =
        findSymbolAddress(Obj, "__ia16_stack_top");
    if (StackBottom && StackTop && *StackTop > *StackBottom) {
      uint64_t StackBase =
          findSymbolAddress(Obj, "__ia16_stack_base").value_or(ImageBase);
      if (StackBase < ImageBase || (StackBase - ImageBase) & 0xf)
        fail("linked MZ stack segment is not paragraph aligned");
      if (*StackBottom < StackBase || *StackTop <= *StackBottom)
        fail("linked MZ stack symbols are inconsistent");
      bool HasStackSection =
          llvm::any_of(Sections, [&](const ImageSection &IS) {
            return IS.IsBSS &&
                   unwrap(IS.Section.getName(),
                          "cannot read ELF section name") == ".stack" &&
                   IS.Address == *StackBottom &&
                   IS.Size == *StackTop - *StackBottom;
          });
      if (!HasStackSection)
        fail("linked MZ stack symbols do not describe the .stack section");
      SS = checked16((StackBase - ImageBase) >> 4, "linked initial SS");
      SP = checked16(*StackTop - StackBase, "linked initial SP");
      StackFromSymbols = true;
    }
  }
  if (SP < 2 || (SP & 1))
    fail("initial MZ SP must be even and at least 2");
  uint64_t StackTop = uint64_t(SS) * 16 + SP;
  if (StackTop > 0x100000 ||
      (!StackFromSymbols && StackTop < MemoryEnd - ImageBase + 2))
    fail("initial MZ stack overlaps the image or exceeds real-mode memory");

  std::vector<DOSRelocation> Relocations =
      collectMZRelocations(Obj, ImageBase, MemoryEnd, true);
  SmallVector<char, 0> Image = buildLoadImage(Sections, ImageBase, FileEnd);
  for (const DOSRelocation &Relocation : Relocations) {
    uint64_t Offset = uint64_t(Relocation.Segment) * 16 + Relocation.Offset;
    uint16_t Value = support::endian::read16le(Image.data() + Offset);
    if (Value < ImageBase / 16)
      fail("MZ loader relocation references a segment below the load image");
    set16(Image, Offset, Value - ImageBase / 16);
  }

  constexpr uint16_t RelocTableOffset = 0x1c;
  uint64_t HeaderBytes = alignTo(RelocTableOffset + Relocations.size() * 4, 16);
  uint16_t HeaderParagraphs = checked16(HeaderBytes / 16, "MZ header size");
  uint64_t TotalBytes = HeaderBytes + Image.size();
  uint16_t Pages = checked16(divideCeil(TotalBytes, uint64_t(512)),
                             "MZ executable page count");
  uint16_t LastPageBytes = static_cast<uint16_t>(TotalBytes % 512);
  // DOS rounds the load module to a paragraph before adding e_minalloc.
  uint64_t LoadedParagraphs = divideCeil(FileEnd - ImageBase, uint64_t(16));
  uint64_t BSSParagraphs =
      divideCeil(MemoryEnd - ImageBase, uint64_t(16)) - LoadedParagraphs;
  uint64_t StackTopParagraphs = divideCeil(StackTop, uint64_t(16));
  uint64_t StackParagraphs = StackTopParagraphs > LoadedParagraphs
                                 ? StackTopParagraphs - LoadedParagraphs
                                 : 0;
  uint16_t RequiredMinAlloc =
      checked16(std::max(BSSParagraphs + MinAlloc, StackParagraphs),
                "minimum allocation including BSS and stack");
  if (MaxAlloc < RequiredMinAlloc)
    fail("maximum allocation is smaller than the required minimum");

  SmallVector<char, 0> Output(HeaderBytes, 0);
  set16(Output, 0x00, 0x5a4d);
  set16(Output, 0x02, LastPageBytes);
  set16(Output, 0x04, Pages);
  set16(Output, 0x06, checked16(Relocations.size(), "MZ relocation count"));
  set16(Output, 0x08, HeaderParagraphs);
  set16(Output, 0x0a, RequiredMinAlloc);
  set16(Output, 0x0c, checked16(MaxAlloc, "maximum allocation"));
  set16(Output, 0x0e, SS);
  set16(Output, 0x10, SP);
  set16(Output, 0x12, 0);
  set16(Output, 0x14, EntryIP);
  set16(Output, 0x16, EntryCS);
  set16(Output, 0x18, RelocTableOffset);
  set16(Output, 0x1a, 0);

  size_t RelocOffset = RelocTableOffset;
  for (const DOSRelocation &Relocation : Relocations) {
    set16(Output, RelocOffset, Relocation.Offset);
    set16(Output, RelocOffset + 2, Relocation.Segment);
    RelocOffset += 4;
  }
  Output.append(Image.begin(), Image.end());
  writeOutput(Output);
}

} // end anonymous namespace

int main(int Argc, char **Argv) {
  InitLLVM X(Argc, Argv);
  cl::ParseCommandLineOptions(Argc, Argv, "LLVM IA-16 DOS executable packer\n");

  ErrorOr<std::unique_ptr<MemoryBuffer>> BufferOrErr =
      MemoryBuffer::getFileOrSTDIN(InputFilename);
  if (!BufferOrErr)
    fail("cannot read input: " + BufferOrErr.getError().message());
  Expected<std::unique_ptr<ObjectFile>> ObjOrErr =
      ObjectFile::createObjectFile((*BufferOrErr)->getMemBufferRef());
  if (!ObjOrErr)
    fail("input is not an object file: " + toString(ObjOrErr.takeError()));
  std::unique_ptr<ObjectFile> Obj = std::move(*ObjOrErr);

  // IA-16 deliberately retains EM_386 interoperability, so an object reader
  // classifies the container as x86. The explicit packer invocation and the
  // IA-16 linker script establish the narrower ABI contract.
  if (!isa<ELF32LEObjectFile>(*Obj) ||
      cast<ELFObjectFileBase>(*Obj).getEMachine() != ELF::EM_386)
    fail("input must be little-endian ELF32 with EM_386");
  if (cast<ELFObjectFileBase>(*Obj).getEType() != ELF::ET_EXEC)
    fail("input must be a statically linked ET_EXEC image");

  Expected<uint64_t> EntryOrErr = Obj->getStartAddress();
  if (!EntryOrErr)
    fail("cannot read ELF entry point: " + toString(EntryOrErr.takeError()));
  std::vector<ImageSection> Sections = collectImageSections(*Obj);
  checkObjectSizes(*Obj);
  if (Format == OutputKind::COM)
    packCOM(*Obj, Sections, *EntryOrErr);
  else
    packMZ(*Obj, Sections, *EntryOrErr);
  return 0;
}
