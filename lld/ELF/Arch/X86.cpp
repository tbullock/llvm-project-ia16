//===- X86.cpp ------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16CodeBanks.h"
#include "OutputSections.h"
#include "RelocScan.h"
#include "SymbolTable.h"
#include "Symbols.h"
#include "SyntheticSections.h"
#include "Target.h"
#include "llvm/Support/Endian.h"

using namespace llvm;
using namespace llvm::support::endian;
using namespace llvm::ELF;
using namespace lld;
using namespace lld::elf;

namespace {
class X86 : public TargetInfo {
public:
  X86(Ctx &);
  void initTargetSpecificSections() override;
  RelExpr getRelExpr(RelType type, const Symbol &s,
                     const uint8_t *loc) const override;
  int64_t getImplicitAddend(const uint8_t *buf, RelType type) const override;
  bool needsRelocationFieldValidation() const override { return true; }
  bool validateRelocation(InputSectionBase &sec, RelType type,
                          uint64_t offset) const override;
  void writeGotPltHeader(uint8_t *buf) const override;
  RelType getDynRel(RelType type) const override;
  void writeGotPlt(uint8_t *buf, const Symbol &s) const override;
  void writeIgotPlt(uint8_t *buf, const Symbol &s) const override;
  void writePltHeader(uint8_t *buf) const override;
  void writePlt(uint8_t *buf, const Symbol &sym,
                uint64_t pltEntryAddr) const override;
  void relocate(uint8_t *loc, const Relocation &rel,
                uint64_t val) const override;
  template <class RelTy>
  void scanSectionImpl(InputSectionBase &sec, Relocs<RelTy> rels,
                       unsigned shard);
  void scanSection(InputSectionBase &sec, unsigned shard) override;
  void relocateAlloc(InputSection &sec, uint8_t *buf) const override;

private:
  void relaxTlsGdToLe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
  void relaxTlsGdToIe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
  void relaxTlsLdToLe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
  void relaxTlsIeToLe(uint8_t *loc, const Relocation &rel, uint64_t val) const;
};
} // namespace

X86::X86(Ctx &ctx) : TargetInfo(ctx) {
  copyRel = R_386_COPY;
  gotRel = R_386_GLOB_DAT;
  pltRel = R_386_JUMP_SLOT;
  iRelativeRel = R_386_IRELATIVE;
  relativeRel = R_386_RELATIVE;
  symbolicRel = R_386_32;
  tlsDescRel = R_386_TLS_DESC;
  tlsGotRel = R_386_TLS_TPOFF;
  tlsModuleIndexRel = R_386_TLS_DTPMOD32;
  tlsOffsetRel = R_386_TLS_DTPOFF32;
  gotBaseSymInGotPlt = true;
  pltHeaderSize = 16;
  pltEntrySize = 16;
  ipltEntrySize = 16;
  trapInstr = {0xcc, 0xcc, 0xcc, 0xcc}; // 0xcc = INT3

  // Align to the non-PAE large page size (known as a superpage or huge page).
  // FreeBSD automatically promotes large, superpage-aligned allocations.
  defaultImageBase = 0x400000;
}

void X86::initTargetSpecificSections() {
  if (ctx.arg.andFeatures & GNU_PROPERTY_X86_FEATURE_1_IBT) {
    ctx.in.ibtPlt = std::make_unique<IBTPltSection>(ctx);
    ctx.inputSections.push_back(ctx.in.ibtPlt.get());
  }
}

// Only needed to support relocations used by relocateNonAlloc and relocateEh.
RelExpr X86::getRelExpr(RelType type, const Symbol &s,
                        const uint8_t *loc) const {
  switch (type) {
  case R_386_8:
  case R_386_16:
  case R_386_32:
  case R_386_HUGE8:
  case R_386_CODEOFF16:
  case R_386_CODESEG16:
  case R_386_FAR32:
  case R_386_HUGE32:
  case R_386_PHUGE32:
  case R_386_PFAR32:
  case R_386_PDATASEL16:
  case R_386_PLINEARHI16:
  case R_386_PHUGE_ABI:
  case R_386_PLOW8:
  case R_386_PLOW16:
  case R_386_PCALL16:
  case R_386_PCODE16:
  case R_386_OFF16:
  case R_386_SEL16:
  case R_386_SEG16:
  case R_386_SUB16:
  case R_386_SUB32:
    return R_ABS;
  case R_386_TLS_LDO_32:
    return R_DTPREL;
  case R_386_PC8:
  case R_386_PC16:
  case R_386_PC32:
    return R_PC;
  case R_386_GOTPC:
    return R_GOTPLTONLY_PC;
  case R_386_GOTOFF:
    return R_GOTPLTREL;
  case R_386_NONE:
    return R_NONE;
  default:
    Err(ctx) << getErrorLoc(ctx, loc) << "unknown relocation (" << type.v
             << ") against symbol " << &s;
    return R_NONE;
  }
}

void X86::writeGotPltHeader(uint8_t *buf) const {
  write32le(buf, ctx.in.dynamic->getVA());
}

void X86::writeGotPlt(uint8_t *buf, const Symbol &s) const {
  // Entries in .got.plt initially points back to the corresponding
  // PLT entries with a fixed offset to skip the first instruction.
  write32le(buf, s.getPltVA(ctx) + 6);
}

void X86::writeIgotPlt(uint8_t *buf, const Symbol &s) const {
  // An x86 entry is the address of the ifunc resolver function.
  write32le(buf, s.getVA(ctx));
}

RelType X86::getDynRel(RelType type) const {
  if (type == R_386_TLS_LE)
    return R_386_TLS_TPOFF;
  if (type == R_386_TLS_LE_32)
    return R_386_TLS_TPOFF32;
  return type;
}

void X86::writePltHeader(uint8_t *buf) const {
  if (ctx.arg.isPic) {
    const uint8_t v[] = {
        0xff, 0xb3, 0x04, 0x00, 0x00, 0x00, // pushl 4(%ebx)
        0xff, 0xa3, 0x08, 0x00, 0x00, 0x00, // jmp *8(%ebx)
        0x90, 0x90, 0x90, 0x90              // nop
    };
    memcpy(buf, v, sizeof(v));
    return;
  }

  const uint8_t pltData[] = {
      0xff, 0x35, 0, 0, 0, 0, // pushl (GOTPLT+4)
      0xff, 0x25, 0, 0, 0, 0, // jmp *(GOTPLT+8)
      0x90, 0x90, 0x90, 0x90, // nop
  };
  memcpy(buf, pltData, sizeof(pltData));
  uint32_t gotPlt = ctx.in.gotPlt->getVA();
  write32le(buf + 2, gotPlt + 4);
  write32le(buf + 8, gotPlt + 8);
}

void X86::writePlt(uint8_t *buf, const Symbol &sym,
                   uint64_t pltEntryAddr) const {
  unsigned relOff = ctx.in.relaPlt->entsize * sym.getPltIdx(ctx);
  if (ctx.arg.isPic) {
    const uint8_t inst[] = {
        0xff, 0xa3, 0, 0, 0, 0, // jmp *foo@GOT(%ebx)
        0x68, 0,    0, 0, 0,    // pushl $reloc_offset
        0xe9, 0,    0, 0, 0,    // jmp .PLT0@PC
    };
    memcpy(buf, inst, sizeof(inst));
    write32le(buf + 2, sym.getGotPltVA(ctx) - ctx.in.gotPlt->getVA());
  } else {
    const uint8_t inst[] = {
        0xff, 0x25, 0, 0, 0, 0, // jmp *foo@GOT
        0x68, 0,    0, 0, 0,    // pushl $reloc_offset
        0xe9, 0,    0, 0, 0,    // jmp .PLT0@PC
    };
    memcpy(buf, inst, sizeof(inst));
    write32le(buf + 2, sym.getGotPltVA(ctx));
  }

  write32le(buf + 7, relOff);
  write32le(buf + 12, ctx.in.plt->getVA() - pltEntryAddr - 16);
}

template <class RelTy>
void X86::scanSectionImpl(InputSectionBase &sec, Relocs<RelTy> rels,
                          unsigned shard) {
  RelocScan rs(ctx, &sec, shard);
  sec.relocations.reserve(rels.size());

  for (auto it = rels.begin(); it != rels.end(); ++it) {
    const RelTy &rel = *it;
    uint32_t symIdx = rel.getSymbol(false);
    Symbol &sym = sec.file->getSymbol(symIdx);
    uint64_t offset = rel.r_offset;
    RelType type = rel.getType(false);
    if (type == R_386_PCALL16 || type == R_386_PCODE16 || type == R_386_OFF16 ||
        type == R_386_SEL16) {
      if (ctx.ia16OutputProtectedMode != true)
        Err(ctx) << sec.getLocation(offset) << ": relocation " << type
                 << " requires explicitly protected IA-16 output";
    }
    if (sym.isUndefined() && symIdx != 0 &&
        rs.maybeReportUndefined(cast<Undefined>(sym), offset))
      continue;
    int64_t addend = rs.getAddend(rel, type);
    RelExpr expr;
    switch (type) {
    case R_386_NONE:
      continue;

      // Absolute relocations:
    case R_386_8:
    case R_386_16:
    case R_386_32:
    case R_386_HUGE8:
    case R_386_CODEOFF16:
    case R_386_CODESEG16:
    case R_386_FAR32:
    case R_386_HUGE32:
    case R_386_PHUGE32:
    case R_386_PFAR32:
    case R_386_PDATASEL16:
    case R_386_PLINEARHI16:
    case R_386_PHUGE_ABI:
    case R_386_PLOW8:
    case R_386_PLOW16:
    case R_386_PCALL16:
    case R_386_PCODE16:
    case R_386_OFF16:
    case R_386_SEL16:
    case R_386_SEG16:
    case R_386_SUB16:
    case R_386_SUB32:
      expr = R_ABS;
      break;

      // PC-relative relocations:
    case R_386_PC8:
    case R_386_PC16:
    case R_386_PC32:
      rs.processR_PC(type, offset, addend, sym);
      continue;

      // PLT-generating relocation:
    case R_386_PLT32:
      rs.processR_PLT_PC(type, offset, addend, sym);
      continue;

      // GOT-related relocations:
    case R_386_GOTPC:
      ctx.in.gotPlt->hasGotPltOffRel.store(true, std::memory_order_relaxed);
      expr = R_GOTPLTONLY_PC;
      break;
    case R_386_GOTOFF:
      ctx.in.gotPlt->hasGotPltOffRel.store(true, std::memory_order_relaxed);
      expr = R_GOTPLTREL;
      break;
    case R_386_GOT32:
    case R_386_GOT32X:
      // R_386_GOT32(X) is used for both absolute GOT access (foo@GOT,
      // non-PIC, G + A => R_GOT) and register-relative GOT access
      // (foo@GOT(%ebx), PIC, G + A - GOT => R_GOTPLT). Both use the same
      // relocation type, so we check the ModRM byte to distinguish them.
      expr = offset && (sec.content().data()[offset - 1] & 0xc7) == 0x5
                 ? R_GOT
                 : R_GOTPLT;
      if (expr == R_GOTPLT)
        ctx.in.gotPlt->hasGotPltOffRel.store(true, std::memory_order_relaxed);
      break;

      // TLS relocations:
    case R_386_TLS_LE:
      if (rs.checkTlsLe(offset, sym, type))
        continue;
      expr = R_TPREL;
      break;
    case R_386_TLS_LE_32:
      if (rs.checkTlsLe(offset, sym, type))
        continue;
      expr = R_TPREL_NEG;
      break;
    case R_386_TLS_IE:
      rs.handleTlsIe(R_GOT, type, offset, addend, sym);
      continue;
    case R_386_TLS_GOTIE:
      ctx.in.gotPlt->hasGotPltOffRel.store(true, std::memory_order_relaxed);
      rs.handleTlsIe(R_GOTPLT, type, offset, addend, sym);
      continue;
    case R_386_TLS_GD:
      ctx.in.gotPlt->hasGotPltOffRel.store(true, std::memory_order_relaxed);
      // Use R_TPREL_NEG for negative TP offset.
      if (rs.handleTlsGd(R_TLSGD_GOTPLT, R_GOTPLT, R_TPREL_NEG, type, offset,
                         addend, sym))
        ++it;
      continue;
    case R_386_TLS_LDM:
      ctx.in.gotPlt->hasGotPltOffRel.store(true, std::memory_order_relaxed);
      if (rs.handleTlsLd(R_TLSLD_GOTPLT, type, offset, addend, sym))
        ++it;
      continue;
    case R_386_TLS_LDO_32:
      sec.addReloc(
          {ctx.arg.shared ? R_DTPREL : R_TPREL, type, offset, addend, &sym});
      continue;
    case R_386_TLS_GOTDESC:
      ctx.in.gotPlt->hasGotPltOffRel.store(true, std::memory_order_relaxed);
      rs.handleTlsDesc(R_TLSDESC_GOTPLT, R_GOTPLT, type, offset, addend, sym);
      continue;
    case R_386_TLS_DESC_CALL:
      // For executables, TLSDESC is optimized to IE or LE. Use R_TPREL as the
      // rewrites for this relocation are identical.
      if (!ctx.arg.shared)
        sec.addReloc({R_TPREL, type, offset, addend, &sym});
      continue;

    default:
      Err(ctx) << getErrorLoc(ctx, sec.content().data() + offset)
               << "unknown relocation (" << type.v << ") against symbol "
               << &sym;
      continue;
    }
    rs.process(expr, type, offset, sym, addend);
  }
}

void X86::scanSection(InputSectionBase &sec, unsigned shard) {
  elf::scanSection1<ELF32LE>(*this, sec, shard);
}

int64_t X86::getImplicitAddend(const uint8_t *buf, RelType type) const {
  switch (type) {
  case R_386_PCALL16:
    return 0;
  case R_386_PLOW8:
  case R_386_8:
  case R_386_PC8:
  case R_386_HUGE8:
    return SignExtend64<8>(*buf);
  case R_386_PCODE16:
  case R_386_OFF16:
    // Protected descriptor offsets and their object-relative addends are
    // unsigned 16-bit quantities.  In particular, 0x8000..0xffff must not be
    // interpreted as negative REL addends.
    return read16le(buf);
  case R_386_CODEOFF16:
  case R_386_CODESEG16:
  case R_386_PLOW16:
  case R_386_16:
  case R_386_PC16:
  case R_386_SEL16:
  case R_386_PDATASEL16:
  case R_386_PLINEARHI16:
  case R_386_SEG16:
  case R_386_SUB16:
    return SignExtend64<16>(read16le(buf));
  case R_386_32:
  case R_386_GLOB_DAT:
  case R_386_GOT32:
  case R_386_GOT32X:
  case R_386_GOTOFF:
  case R_386_GOTPC:
  case R_386_IRELATIVE:
  case R_386_PC32:
  case R_386_PLT32:
  case R_386_RELATIVE:
  case R_386_SUB32:
  case R_386_FAR32:
  case R_386_HUGE32:
  case R_386_PHUGE32:
  case R_386_PFAR32:
  case R_386_PHUGE_ABI:
  case R_386_TLS_GOTDESC:
  case R_386_TLS_DESC_CALL:
  case R_386_TLS_DTPMOD32:
  case R_386_TLS_DTPOFF32:
  case R_386_TLS_LDO_32:
  case R_386_TLS_LDM:
  case R_386_TLS_IE:
  case R_386_TLS_IE_32:
  case R_386_TLS_LE:
  case R_386_TLS_LE_32:
  case R_386_TLS_GD:
  case R_386_TLS_GD_32:
  case R_386_TLS_GOTIE:
  case R_386_TLS_TPOFF:
  case R_386_TLS_TPOFF32:
    return SignExtend64<32>(read32le(buf));
  case R_386_TLS_DESC:
    return SignExtend64<32>(read32le(buf + 4));
  case R_386_NONE:
  case R_386_JUMP_SLOT:
    // These relocations are defined as not having an implicit addend.
    return 0;
  default:
    // getRelExpr diagnoses unknown relocations and returns R_NONE. Use a dummy
    // addend until that happens because REL processing reads the addend first.
    return 0;
  }
}

bool X86::validateRelocation(InputSectionBase &sec, RelType type,
                             uint64_t offset) const {
  if ((type == R_386_PCALL16 || type == R_386_PCODE16 || type == R_386_OFF16 ||
       type == R_386_SEL16) &&
      ctx.ia16OutputProtectedMode != true) {
    ErrAlways(ctx) << sec.getLocation(offset) << ": relocation " << type
                   << " requires explicitly protected IA-16 output";
    return false;
  }
  if ((type == R_386_FAR32 || type == R_386_HUGE32 || type == R_386_CODEOFF16 ||
       type == R_386_CODESEG16) &&
      ctx.ia16OutputProtectedMode == true) {
    ErrAlways(ctx) << sec.getLocation(offset) << ": relocation " << type
                   << " is invalid in IA-16 protected-mode output";
    return false;
  }

  if (type >= R_386_PHUGE32 && type <= R_386_PLOW16 && !ctx.ia16LinearHuge) {
    ErrAlways(ctx) << sec.getLocation(offset)
                   << ": protected huge relocation requires ABI 0.6";
    return false;
  }
  if (type == R_386_PCODE16 && (sec.flags & SHF_EXECINSTR) &&
      !(sec.flags & SHF_ALLOC)) {
    ErrAlways(ctx) << sec.getLocation(offset)
                   << ": protected near-code reference requires an allocated "
                      "executable input";
    return false;
  }
  if (type == R_386_PCALL16) {
    if (sec.type != SHT_PROGBITS ||
        (sec.flags & (SHF_ALLOC | SHF_EXECINSTR)) !=
            (SHF_ALLOC | SHF_EXECINSTR) ||
        offset >= sec.getSize()) {
      ErrAlways(ctx) << sec.getLocation(offset)
                     << ": protected near-call marker requires an executable "
                        "input instruction";
      return false;
    }
    return true;
  }
  unsigned fieldSize;
  switch (type) {
  case R_386_PLOW8:
  case R_386_HUGE8:
    fieldSize = 1;
    break;
  case R_386_PLOW16:
  case R_386_CODEOFF16:
  case R_386_CODESEG16:
  case R_386_SEG16:
  case R_386_SUB16:
  case R_386_PCODE16:
  case R_386_OFF16:
  case R_386_SEL16:
  case R_386_PDATASEL16:
  case R_386_PLINEARHI16:
    fieldSize = 2;
    break;
  case R_386_SUB32:
  case R_386_FAR32:
  case R_386_HUGE32:
  case R_386_PHUGE32:
  case R_386_PFAR32:
  case R_386_PHUGE_ABI:
    fieldSize = 4;
    break;
  default:
    return true;
  }

  const uint64_t sectionSize = sec.getSize();
  const uint64_t available = offset < sectionSize ? sectionSize - offset : 0;
  if (offset > sectionSize || fieldSize > available) {
    ErrAlways(ctx) << sec.getLocation(offset) << ": relocation " << type
                   << " requires a " << fieldSize
                   << "-byte field, but the section has " << available
                   << " bytes available";
    return false;
  }

  // These IA-16 ELF REL relocations obtain their addends from the relocated
  // field. SHT_NOBITS has a logical size but no backing contents, so accepting
  // one would make addend extraction dereference a null buffer.
  if (sec.type == SHT_NOBITS) {
    ErrAlways(ctx) << sec.getLocation(offset) << ": relocation " << type
                   << " requires an initialized field and cannot be used in "
                      "an SHT_NOBITS section";
    return false;
  }

  // IA-16 uses ELF REL, so the selector addend is the original field.  Check
  // this object-format invariant before GC, relocation scanning, or -r raw
  // relocation copying can bypass the final relocation path.
  if ((type == R_386_SEL16 || type == R_386_CODESEG16 ||
       type == R_386_PDATASEL16 || type == R_386_PLINEARHI16) &&
      read16le(sec.content().data() + offset) != 0) {
    ErrAlways(ctx) << sec.getLocation(offset) << ": relocation " << type
                   << " requires a zero field addend";
    return false;
  }
  if (type == R_386_PHUGE_ABI && read32le(sec.content().data() + offset) != 0) {
    ErrAlways(ctx) << sec.getLocation(offset)
                   << ": protected huge feature requires a zero addend";
    return false;
  }
  return true;
}

bool elf::isIA16NearCodeTarget(const Symbol &symbol, int64_t addend) {
  const auto *defined = dyn_cast<Defined>(&symbol);
  const auto *input =
      defined ? dyn_cast_or_null<InputSectionBase>(defined->section) : nullptr;
  return input &&
         (input->flags & (SHF_ALLOC | SHF_EXECINSTR)) ==
             (SHF_ALLOC | SHF_EXECINSTR) &&
         defined->value < input->getSize() &&
         (addend >= 0 ? uint64_t(addend) < input->getSize() - defined->value
                      : uint64_t(-(addend + 1)) + 1 <= defined->value);
}

// Protected VMAs encode selector:offset. Legacy one-bank scripts need no
// policy symbol: the entry code selector designates their implicit AS4 bank.
static uint64_t protectedNearCodeBase(Ctx &ctx) {
  if (const Symbol *base = ctx.symtab->find("__ia16_code_base"))
    if (base->isDefined())
      return base->getVA(ctx);
  if (const Symbol *entry = ctx.symtab->find(ctx.arg.entry))
    if (OutputSection *out = entry->getOutputSection())
      if (out->flags & SHF_EXECINSTR)
        return out->addr & ~uint64_t(0xffff);
  uint64_t entryAddress;
  if (!StringRef(ctx.arg.entry).getAsInteger(0, entryAddress))
    for (OutputSection *out : ctx.outputSections)
      if ((out->flags & (SHF_ALLOC | SHF_EXECINSTR)) ==
              (SHF_ALLOC | SHF_EXECINSTR) &&
          entryAddress >= out->addr && entryAddress - out->addr < out->size)
        return entryAddress & ~uint64_t(0xffff);
  uint64_t base = UINT64_MAX;
  for (OutputSection *out : ctx.outputSections)
    if ((out->flags & (SHF_ALLOC | SHF_EXECINSTR)) ==
            (SHF_ALLOC | SHF_EXECINSTR) &&
        out->size)
      base = std::min(base, out->addr & ~uint64_t(0xffff));
  return base;
}

static bool protectedExecutableOutput(const OutputSection *out) {
  return out && out->type == SHT_PROGBITS &&
         (out->flags & (SHF_ALLOC | SHF_EXECINSTR)) ==
             (SHF_ALLOC | SHF_EXECINSTR) &&
         out->ptLoad && (out->ptLoad->p_flags & PF_X);
}

void X86::relocate(uint8_t *loc, const Relocation &rel, uint64_t val) const {
  if ((rel.type == R_386_FAR32 || rel.type == R_386_HUGE32 ||
       rel.type == R_386_CODEOFF16 || rel.type == R_386_CODESEG16) &&
      ctx.ia16OutputProtectedMode.value_or(false)) {
    Err(ctx) << getErrorLoc(ctx, loc) << "relocation " << rel.type
             << " is invalid in IA-16 protected-mode output";
    return;
  }
  if (rel.type == R_386_SEG16 && ctx.ia16OutputProtectedMode.value_or(false)) {
    Err(ctx) << getErrorLoc(ctx, loc)
             << "relocation R_386_SEG16 is invalid in IA-16 protected-mode "
                "output";
    return;
  }

  if ((rel.type == R_386_PCALL16 || rel.type == R_386_PCODE16 ||
       rel.type == R_386_OFF16 || rel.type == R_386_SEL16) &&
      ctx.ia16OutputProtectedMode != true) {
    Err(ctx) << getErrorLoc(ctx, loc) << "relocation " << rel.type
             << " requires explicitly protected IA-16 output";
    return;
  }

  if (rel.type >= R_386_PHUGE32 && rel.type <= R_386_PLOW16 &&
      !ctx.ia16LinearHuge) {
    Err(ctx) << getErrorLoc(ctx, loc)
             << "protected huge relocation requires ABI 0.6";
    return;
  }
  switch (rel.type) {
  case R_386_PHUGE_ABI:
    if (rel.addend != 0 || val != 0) {
      Err(ctx) << getErrorLoc(ctx, loc)
               << "invalid protected huge feature marker";
      return;
    }
    write32le(loc, 0x50480600);
    break;
  case R_386_PHUGE32:
  case R_386_PFAR32:
  case R_386_PDATASEL16:
  case R_386_PLINEARHI16:
  case R_386_PLOW8:
  case R_386_PLOW16: {
    OutputSection *Sec = rel.sym ? rel.sym->getOutputSection() : nullptr;
    bool NearBase = rel.sym &&
                    (rel.sym->getName() == "__ia16_data_base" ||
                     rel.sym->getName() == "__ia16_stack_base") &&
                    rel.sym->isDefined();
    if ((!Sec && !NearBase) || (Sec && (Sec->flags & SHF_EXECINSTR))) {
      Err(ctx) << getErrorLoc(ctx, loc)
               << "protected huge data relocation requires a data symbol";
      return;
    }
    int64_t Base = static_cast<int64_t>(val - rel.addend);
    int64_t Addend = rel.addend;
    int64_t ObjectStart = Base;
    bool Low = rel.type == R_386_PLOW8 || rel.type == R_386_PLOW16;
    if (Low && !NearBase) {
      // A narrow integer field preserves only its modular addend. Check the
      // base below, without treating the discarded high bits as a pointer.
      if (Base <= 0 || Base >= 0x10000000) {
        Err(ctx)
            << getErrorLoc(ctx, loc)
            << "protected huge narrow observation has an invalid data base";
        return;
      }
      if (rel.type == R_386_PLOW8)
        *loc = (Base + Addend) & 0xff;
      else
        write16le(loc, (Base + Addend) & 0xffff);
      break;
    }
    if (NearBase) {
      if (!Base || (Base & 0xfffff) || Base > 0xfff00000 || Addend <= 0 ||
          Addend > 0xffff) {
        Err(ctx) << getErrorLoc(ctx, loc)
                 << "invalid protected huge near integer constructor";
        return;
      }
      Base >>= 4;
    }
    // The emitter normalizes narrow object-relative arithmetic at the cast
    // boundary. Subsequent logical arithmetic retains its full signed width.
    if (Base >= 0 && Base < 0x10000) {
      int64_t Offset = Base + Addend;
      if (Offset <= 0 || Offset > 0xffff) {
        Err(ctx) << getErrorLoc(ctx, loc)
                 << "protected huge near address is outside its implicit arena";
        return;
      }
      if (rel.sym->getSize() &&
          (Offset < Base || uint64_t(Offset - Base) > rel.sym->getSize())) {
        Err(ctx) << getErrorLoc(ctx, loc)
                 << "protected huge near addend exceeds its object";
        return;
      }
      const Symbol *DS = ctx.symtab->find("__ia16_data_base");
      uint64_t Encoded = DS && DS->isDefined() ? DS->getVA(ctx) : 0;
      if (!Encoded || (Encoded & 0xfffff) || Encoded > 0xfff00000) {
        Err(ctx) << getErrorLoc(ctx, loc)
                 << "protected huge near mapping requires a canonical "
                    "__ia16_data_base";
        return;
      }
      ObjectStart = static_cast<int64_t>(Encoded >> 4) + Base;
      Base = static_cast<int64_t>(Encoded >> 4);
      Addend = Offset;
    } else if (rel.sym->getSize() &&
               (Addend < 0 || uint64_t(Addend) > rel.sym->getSize())) {
      Err(ctx) << getErrorLoc(ctx, loc)
               << "protected huge addend exceeds its object";
      return;
    }
    int64_t Logical = Base + Addend;
    if (Logical <= 0 || Logical >= 0x10000000) {
      reportRangeError(ctx, loc, rel, Twine(Logical), 1, 0x0fffffff);
      return;
    }
    if ((rel.type == R_386_PFAR32 || rel.type == R_386_PDATASEL16) &&
        rel.sym->getSize() &&
        (rel.sym->getSize() > 0x7fff ||
         (ObjectStart & 0xffff) + rel.sym->getSize() > 0xffff)) {
      Err(ctx) << getErrorLoc(ctx, loc)
               << "protected huge AS1 object must fit 32767 bytes and one "
                  "canonical window including one-past";
      return;
    }
    if (rel.type == R_386_PLOW8)
      *loc = Logical & 0xff;
    else if (rel.type == R_386_PLOW16)
      write16le(loc, Logical & 0xffff);
    else if (rel.type == R_386_PHUGE32)
      write32le(loc, Logical);
    else if (rel.type == R_386_PFAR32) {
      write32le(loc, ((Logical & 0xffff0000) << 4) | (Logical & 0xffff));
    } else if (rel.type == R_386_PDATASEL16)
      write16le(loc, (Logical >> 12) & 0xfff0);
    else
      write16le(loc, Logical >> 16);
    break;
  }
  case R_386_8:
    // R_386_{PC,}{8,16} are not part of the i386 psABI, but they are
    // being used for some 16-bit programs such as boot loaders, so
    // we want to support them.
    checkIntUInt(ctx, loc, val, 8, rel);
    *loc = val;
    break;
  case R_386_PC8:
    checkInt(ctx, loc, val, 8, rel);
    *loc = val;
    break;
  case R_386_HUGE8:
    // Low nibble of the normalized real-mode linear address.
    *loc = val & 0xf;
    break;
  case R_386_CODEOFF16:
  case R_386_CODESEG16: {
    OutputSection *codeSection =
        rel.sym ? rel.sym->getOutputSection() : nullptr;
    if (!codeSection || !(codeSection->flags & SHF_EXECINSTR)) {
      Err(ctx) << getErrorLoc(ctx, loc) << "relocation " << rel.type
               << " requires a symbol in an executable output section";
      return;
    }
    const uint64_t base = codeSection->addr & ~uint64_t(15);
    if (rel.type == R_386_CODESEG16) {
      if (rel.addend != 0) {
        Err(ctx) << getErrorLoc(ctx, loc)
                 << "relocation R_386_CODESEG16 requires a zero field addend";
        return;
      }
      if (base > 0xfffff)
        reportRangeError(ctx, loc, rel, Twine(base), 0, 0xfffff);
      write16le(loc, base >> 4);
    } else {
      const int64_t offset =
          static_cast<int64_t>(val) - static_cast<int64_t>(base);
      if (offset < 0 || offset > 0xffff)
        reportRangeError(ctx, loc, rel, Twine(offset), 0, 0xffff);
      if (val > 0xfffff)
        reportRangeError(ctx, loc, rel, Twine(val), 0, 0xfffff);
      write16le(loc, offset);
    }
    break;
  }
  case R_386_FAR32: {
    const uint64_t symbolValue = val - rel.addend;
    const int64_t offset = (symbolValue & 15) + rel.addend;
    const int64_t linear = static_cast<int64_t>(symbolValue) + rel.addend;
    if (offset < 0 || offset > 0xffff)
      reportRangeError(ctx, loc, rel, Twine(offset), 0, 0xffff);
    if (linear < 0 || linear > 0xfffff)
      reportRangeError(ctx, loc, rel, Twine(linear), 0, 0xfffff);
    write32le(loc, ((symbolValue >> 4) << 16) | (offset & 0xffff));
    break;
  }
  case R_386_HUGE32:
    if (val > 0xfffff)
      reportRangeError(ctx, loc, rel, Twine(val), 0, 0xfffff);
    write32le(loc, ((val >> 4) << 16) | (val & 15));
    break;
  case R_386_16:
    checkIntUInt(ctx, loc, val, 16, rel);
    write16le(loc, val);
    break;
  case R_386_PCALL16:
    return; // A placement constraint only; no instruction bytes are modified.
  case R_386_PCODE16: {
    OutputSection *target = rel.sym ? rel.sym->getOutputSection() : nullptr;
    const uint64_t base = protectedNearCodeBase(ctx);
    const int64_t effective = int64_t(uint32_t(val - rel.addend)) + rel.addend;
    const bool owned = rel.sym && isIA16NearCodeTarget(*rel.sym, rel.addend);
    val = uint32_t(val);
    if (!owned || effective < 0 || effective > UINT32_MAX || (base & 0xffff) ||
        !protectedExecutableOutput(target) || val < base ||
        val - base > 0xffff || val < target->addr ||
        val >= target->addr + target->size) {
      Err(ctx) << getErrorLoc(ctx, loc)
               << "protected IA-16 near-code target is outside its primary "
                  "code bank";
      return;
    }
    write16le(loc, val - base);
    break;
  }
  case R_386_OFF16: {
    const uint32_t symbolValue = static_cast<uint32_t>(val - rel.addend);
    const int64_t descriptorOffset =
        static_cast<int64_t>(symbolValue & 0xffff) + rel.addend;
    if (descriptorOffset < 0 || descriptorOffset > 0xffff)
      reportRangeError(ctx, loc, rel, Twine(descriptorOffset), 0, 0xffff);
    write16le(loc, descriptorOffset);
    break;
  }
  case R_386_SEL16: {
    if (rel.addend != 0) {
      Err(ctx) << getErrorLoc(ctx, loc)
               << "relocation R_386_SEL16 requires a zero field addend";
      return;
    }
    const uint32_t symbolValue = static_cast<uint32_t>(val);
    write16le(loc, symbolValue >> 16);
    break;
  }
  case R_386_PC16:
    // R_386_PC16 is normally used with 16 bit code. In that situation
    // the PC is 16 bits, just like the addend. This means that it can
    // point from any 16 bit address to any other if the possibility
    // of wrapping is included.
    // The only restriction we have to check then is that the destination
    // address fits in 16 bits. That is impossible to do here. The problem is
    // that we are passed the final value, which already had the
    // current location subtracted from it.
    // We just check that Val fits in 17 bits. This misses some cases, but
    // should have no false positives.
    checkInt(ctx, loc, val, 17, rel);
    write16le(loc, val);
    break;
  case R_386_SEG16: {
    // Paragraph containing the real-mode linear address.
    int64_t paragraph = static_cast<int64_t>(val) >> 4;
    checkIntUInt(ctx, loc, paragraph, 16, rel);
    write16le(loc, paragraph);
    break;
  }
  case R_386_SUB16:
    // The standalone REL expression is A-S. Paired expressions are handled
    // cumulatively in relocateAlloc(), where the preceding relocated value is
    // available.
    val = rel.addend - static_cast<uint32_t>(val - rel.addend);
    checkInt(ctx, loc, val, 16, rel);
    write16le(loc, val);
    break;
  case R_386_SUB32:
    // Recover the unsigned ELF32 symbol address from the sign-extended S+A
    // before checking the standalone signed A-S expression.
    val = rel.addend - static_cast<uint32_t>(val - rel.addend);
    checkInt(ctx, loc, val, 32, rel);
    write32le(loc, val);
    break;
  case R_386_32:
  case R_386_GOT32:
  case R_386_GOT32X:
  case R_386_GOTOFF:
  case R_386_GOTPC:
  case R_386_PC32:
  case R_386_PLT32:
  case R_386_RELATIVE:
  case R_386_TLS_GOTDESC:
  case R_386_TLS_DESC_CALL:
  case R_386_TLS_DTPMOD32:
  case R_386_TLS_DTPOFF32:
  case R_386_TLS_GD:
  case R_386_TLS_GOTIE:
  case R_386_TLS_IE:
  case R_386_TLS_LDM:
  case R_386_TLS_LDO_32:
  case R_386_TLS_LE:
  case R_386_TLS_LE_32:
  case R_386_TLS_TPOFF:
  case R_386_TLS_TPOFF32:
    checkInt(ctx, loc, val, 32, rel);
    write32le(loc, val);
    break;
  case R_386_TLS_DESC:
    // The addend is stored in the second 32-bit word.
    write32le(loc + 4, val);
    break;
  default:
    llvm_unreachable("unknown relocation");
  }
}

void X86::relaxTlsGdToLe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  if (rel.type == R_386_TLS_GD) {
    // Convert (loc[-2] == 0x04)
    //   leal x@tlsgd(, %ebx, 1), %eax
    //   call ___tls_get_addr@plt
    // or
    //   leal x@tlsgd(%reg), %eax
    //   call *___tls_get_addr@got(%reg)
    // to
    const uint8_t inst[] = {
        0x65, 0xa1, 0x00, 0x00, 0x00, 0x00, // movl %gs:0, %eax
        0x81, 0xe8, 0,    0,    0,    0,    // subl x@ntpoff(%ebx), %eax
    };
    uint8_t *w = loc[-2] == 0x04 ? loc - 3 : loc - 2;
    memcpy(w, inst, sizeof(inst));
    write32le(w + 8, val);
  } else if (rel.type == R_386_TLS_GOTDESC) {
    // Convert leal x@tlsdesc(%ebx), %eax to leal x@ntpoff, %eax.
    //
    // Note: call *x@tlsdesc(%eax) may not immediately follow this instruction.
    if (memcmp(loc - 2, "\x8d\x83", 2)) {
      ErrAlways(ctx)
          << getErrorLoc(ctx, loc - 2)
          << "R_386_TLS_GOTDESC must be used in leal x@tlsdesc(%ebx), %eax";
      return;
    }
    loc[-1] = 0x05;
    write32le(loc, val);
  } else {
    // Convert call *x@tlsdesc(%eax) to xchg ax, ax.
    assert(rel.type == R_386_TLS_DESC_CALL);
    loc[0] = 0x66;
    loc[1] = 0x90;
  }
}

void X86::relaxTlsGdToIe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  if (rel.type == R_386_TLS_GD) {
    // Convert (loc[-2] == 0x04)
    //   leal x@tlsgd(, %ebx, 1), %eax
    //   call ___tls_get_addr@plt
    // or
    //   leal x@tlsgd(%reg), %eax
    //   call *___tls_get_addr@got(%reg)
    const uint8_t inst[] = {
        0x65, 0xa1, 0x00, 0x00, 0x00, 0x00, // movl %gs:0, %eax
        0x03, 0x83, 0,    0,    0,    0,    // addl x@gottpoff(%ebx), %eax
    };
    uint8_t *w = loc[-2] == 0x04 ? loc - 3 : loc - 2;
    memcpy(w, inst, sizeof(inst));
    write32le(w + 8, val);
  } else if (rel.type == R_386_TLS_GOTDESC) {
    // Convert leal x@tlsdesc(%ebx), %eax to movl x@gotntpoff(%ebx), %eax.
    if (memcmp(loc - 2, "\x8d\x83", 2)) {
      ErrAlways(ctx)
          << getErrorLoc(ctx, loc - 2)
          << "R_386_TLS_GOTDESC must be used in leal x@tlsdesc(%ebx), %eax";
      return;
    }
    loc[-2] = 0x8b;
    write32le(loc, val);
  }
}

// In some conditions, relocations can be optimized to avoid using GOT.
// This function does that for Initial Exec to Local Exec case.
void X86::relaxTlsIeToLe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  // Ulrich's document section 6.2 says that @gotntpoff can
  // be used with MOVL or ADDL instructions.
  // @indntpoff is similar to @gotntpoff, but for use in
  // position dependent code.
  uint8_t reg = (loc[-1] >> 3) & 7;

  if (rel.type == R_386_TLS_IE) {
    if (loc[-1] == 0xa1) {
      // "movl foo@indntpoff,%eax" -> "movl $foo,%eax"
      // This case is different from the generic case below because
      // this is a 5 byte instruction while below is 6 bytes.
      loc[-1] = 0xb8;
    } else if (loc[-2] == 0x8b) {
      // "movl foo@indntpoff,%reg" -> "movl $foo,%reg"
      loc[-2] = 0xc7;
      loc[-1] = 0xc0 | reg;
    } else {
      // "addl foo@indntpoff,%reg" -> "addl $foo,%reg"
      loc[-2] = 0x81;
      loc[-1] = 0xc0 | reg;
    }
  } else {
    assert(rel.type == R_386_TLS_GOTIE);
    if (loc[-2] == 0x8b) {
      // "movl foo@gottpoff(%rip),%reg" -> "movl $foo,%reg"
      loc[-2] = 0xc7;
      loc[-1] = 0xc0 | reg;
    } else {
      // "addl foo@gotntpoff(%rip),%reg" -> "leal foo(%reg),%reg"
      loc[-2] = 0x8d;
      loc[-1] = 0x80 | (reg << 3) | reg;
    }
  }
  write32le(loc, val);
}

void X86::relaxTlsLdToLe(uint8_t *loc, const Relocation &rel,
                         uint64_t val) const {
  if (rel.type == R_386_TLS_LDO_32) {
    write32le(loc, val);
    return;
  }

  if (loc[4] == 0xe8) {
    // Convert
    //   leal x(%reg),%eax
    //   call ___tls_get_addr@plt
    // to
    const uint8_t inst[] = {
        0x65, 0xa1, 0x00, 0x00, 0x00, 0x00, // movl %gs:0,%eax
        0x90,                               // nop
        0x8d, 0x74, 0x26, 0x00,             // leal 0(%esi,1),%esi
    };
    memcpy(loc - 2, inst, sizeof(inst));
    return;
  }

  // Convert
  //   leal x(%reg),%eax
  //   call *___tls_get_addr@got(%reg)
  // to
  const uint8_t inst[] = {
      0x65, 0xa1, 0x00, 0x00, 0x00, 0x00, // movl %gs:0,%eax
      0x8d, 0xb6, 0x00, 0x00, 0x00, 0x00, // leal (%esi),%esi
  };
  memcpy(loc - 2, inst, sizeof(inst));
}

void X86::relocateAlloc(InputSection &sec, uint8_t *buf) const {
  uint64_t secAddr = sec.getOutputSection()->addr + sec.outSecOff;
  ArrayRef<Relocation> relocs = sec.relocs();
  for (size_t i = 0; i != relocs.size(); ++i) {
    const Relocation &rel = relocs[i];
    uint8_t *loc = buf + rel.offset;
    if ((rel.type == R_386_PCALL16 ||
         (rel.type == R_386_PCODE16 && (sec.flags & SHF_EXECINSTR))) &&
        (!protectedExecutableOutput(sec.getOutputSection()) ||
         ((secAddr + rel.offset) & ~uint64_t(0xffff)) !=
             protectedNearCodeBase(ctx))) {
      Err(ctx) << sec.getLocation(rel.offset)
               << ": protected IA-16 near-code reference is outside its "
                  "primary code bank";
      continue;
    }
    if (ctx.arg.ia16AutoCodeBanks &&
        (rel.type == R_386_PC16 || rel.type == R_386_PC8)) {
      OutputSection *bank = sec.getOutputSection();
      const uint64_t target =
          rel.sym->getVA(ctx, rel.addend + (rel.type == R_386_PC16 ? 2 : 1));
      if (rel.sym->getOutputSection() != bank || target < bank->addr ||
          target >= bank->addr + bank->size) {
        Err(ctx) << sec.getLocation(rel.offset)
                 << ": internal IA-16 placement error: near relocation crosses "
                    "code banks";
        continue;
      }
    }
    const uint64_t val =
        SignExtend64(sec.getRelocTargetVA(ctx, rel, secAddr + rel.offset), 32);

    // IA-16 far-code references are emitted as a three-relocation expression:
    // the target minus __ia16_code_base at the offset word, followed by the
    // paragraph of __ia16_code_base at the segment word.  The fixed base was
    // sufficient while all code lived in one output section, but medium and
    // large programs place far functions in distinct code sections.  Resolve
    // this established expression against the target's actual output section
    // so the offset remains within that 64 KiB code segment.  Keep the input
    // relocation spelling unchanged for ABI v0.3 object compatibility.
    if (rel.type == R_386_16 && i + 2 < relocs.size() &&
        relocs[i + 1].offset == rel.offset &&
        relocs[i + 1].type == R_386_SUB16 &&
        relocs[i + 1].sym->getName() == "__ia16_code_base" &&
        relocs[i + 2].offset == rel.offset + 2 &&
        relocs[i + 2].type == R_386_SEG16 &&
        relocs[i + 2].sym->getName() == "__ia16_code_base") {
      if (OutputSection *targetSection = rel.sym->getOutputSection()) {
        uint64_t segmentBase = targetSection->addr & ~uint64_t(0xf);
        if (ctx.arg.ia16AutoCodeBanks &&
            (val < targetSection->addr ||
             val >= targetSection->addr + targetSection->size)) {
          Err(ctx) << sec.getLocation(rel.offset)
                   << ": IA-16 far-code expression effective target is outside "
                      "its code bank";
          i += 2;
          continue;
        }
        int64_t segmentOffset =
            static_cast<int64_t>(val) - static_cast<int64_t>(segmentBase);
        checkIntUInt(ctx, loc, segmentOffset, 16, rel);
        write16le(loc, segmentOffset);
        relocate(buf + relocs[i + 2].offset, relocs[i + 2],
                 segmentBase + relocs[i + 2].addend);
        i += 2;
        continue;
      }
    }

    if (ctx.arg.ia16AutoCodeBanks && rel.type == R_386_16 &&
        i + 1 < relocs.size() && relocs[i + 1].offset == rel.offset &&
        relocs[i + 1].type == R_386_SUB16 &&
        relocs[i + 1].sym->getName() == "__ia16_code_base") {
      OutputSection *bank = sec.getOutputSection();
      if (rel.sym->getOutputSection() != bank || val < bank->addr ||
          val >= bank->addr + bank->size) {
        Err(ctx) << sec.getLocation(rel.offset)
                 << ": IA-16 near-code expression effective target is outside "
                    "its primary code bank";
        ++i;
        continue;
      }
    }

    // SEGELF represents symbol differences using adjacent relocations at one
    // offset. The second and later relocation use the result already written
    // at the location, rather than the original implicit addend recorded for
    // every ELF REL entry.
    const bool continuesExpression =
        i != 0 && relocs[i - 1].offset == rel.offset;
    if ((rel.type == R_386_OFF16 || rel.type == R_386_SEL16) &&
        continuesExpression) {
      const int64_t cumulativeAddend = getImplicitAddend(loc, rel.type);
      const uint32_t symbolValue = static_cast<uint32_t>(val - rel.addend);
      Relocation cumulativeRel = rel;
      cumulativeRel.addend = cumulativeAddend;
      relocate(loc, cumulativeRel, symbolValue + cumulativeAddend);
      continue;
    }
    if (rel.type == R_386_SEG16 && continuesExpression) {
      const uint64_t symbolValue = val - rel.addend;
      relocate(loc, rel, symbolValue + getImplicitAddend(loc, rel.type));
      continue;
    }
    if (rel.type == R_386_SUB16 && continuesExpression) {
      const uint64_t symbolValue = static_cast<uint32_t>(val - rel.addend);
      const int64_t result = getImplicitAddend(loc, rel.type) - symbolValue;
      // The conventional R_386_16/R_386_SUB16 pair may have an out-of-range
      // intermediate value. Other chains must diagnose cumulative overflow.
      if (relocs[i - 1].type != R_386_16)
        checkInt(ctx, loc, result, 16, rel);
      write16le(loc, result);
      continue;
    }
    if (rel.type == R_386_SUB32 && continuesExpression) {
      const int64_t cumulativeAddend = SignExtend64(read32le(loc), 32);
      const int64_t symbolValue = static_cast<uint32_t>(val - rel.addend);
      const int64_t result = cumulativeAddend - symbolValue;
      checkInt(ctx, loc, result, 32, rel);
      write32le(loc, result);
      continue;
    }
    if (rel.type == R_386_HUGE8 && continuesExpression) {
      const uint64_t symbolValue = val - rel.addend;
      relocate(loc, rel, symbolValue + getImplicitAddend(loc, rel.type));
      continue;
    }

    // A symbol difference can exceed 16 bits before its adjacent subtraction
    // is applied even though the final result is representable.
    if (rel.type == R_386_16 && i + 1 != relocs.size() &&
        relocs[i + 1].offset == rel.offset &&
        relocs[i + 1].type == R_386_SUB16) {
      write16le(loc, val);
      continue;
    }

    switch (rel.type) {
    case R_386_TLS_GD:
    case R_386_TLS_GOTDESC:
    case R_386_TLS_DESC_CALL:
      if (rel.expr == R_TPREL || rel.expr == R_TPREL_NEG)
        relaxTlsGdToLe(loc, rel, val);
      else if (rel.expr == R_GOTPLT)
        relaxTlsGdToIe(loc, rel, val);
      else
        relocate(loc, rel, val);
      continue;
    case R_386_TLS_LDM:
    case R_386_TLS_LDO_32:
      if (rel.expr == R_TPREL)
        relaxTlsLdToLe(loc, rel, val);
      else
        relocate(loc, rel, val);
      continue;
    case R_386_TLS_IE:
    case R_386_TLS_GOTIE:
      if (rel.expr == R_TPREL)
        relaxTlsIeToLe(loc, rel, val);
      else
        relocate(loc, rel, val);
      continue;
    default:
      relocate(loc, rel, val);
      break;
    }
  }
}

// If Intel Indirect Branch Tracking is enabled, we have to emit special PLT
// entries containing endbr32 instructions. A PLT entry will be split into two
// parts, one in .plt.sec (writePlt), and the other in .plt (writeIBTPlt).
namespace {
class IntelIBT : public X86 {
public:
  IntelIBT(Ctx &ctx) : X86(ctx) { pltHeaderSize = 0; }
  void writeGotPlt(uint8_t *buf, const Symbol &s) const override;
  void writePlt(uint8_t *buf, const Symbol &sym,
                uint64_t pltEntryAddr) const override;
  void writeIBTPlt(uint8_t *buf, size_t numEntries) const override;

  static const unsigned IBTPltHeaderSize = 16;
};
} // namespace

void IntelIBT::writeGotPlt(uint8_t *buf, const Symbol &s) const {
  uint64_t va = ctx.in.ibtPlt->getVA() + IBTPltHeaderSize +
                s.getPltIdx(ctx) * pltEntrySize;
  write32le(buf, va);
}

void IntelIBT::writePlt(uint8_t *buf, const Symbol &sym,
                        uint64_t /*pltEntryAddr*/) const {
  if (ctx.arg.isPic) {
    const uint8_t inst[] = {
        0xf3, 0x0f, 0x1e, 0xfb,       // endbr32
        0xff, 0xa3, 0,    0,    0, 0, // jmp *name@GOT(%ebx)
        0x66, 0x0f, 0x1f, 0x44, 0, 0, // nop
    };
    memcpy(buf, inst, sizeof(inst));
    write32le(buf + 6, sym.getGotPltVA(ctx) - ctx.in.gotPlt->getVA());
    return;
  }

  const uint8_t inst[] = {
      0xf3, 0x0f, 0x1e, 0xfb,       // endbr32
      0xff, 0x25, 0,    0,    0, 0, // jmp *foo@GOT
      0x66, 0x0f, 0x1f, 0x44, 0, 0, // nop
  };
  memcpy(buf, inst, sizeof(inst));
  write32le(buf + 6, sym.getGotPltVA(ctx));
}

void IntelIBT::writeIBTPlt(uint8_t *buf, size_t numEntries) const {
  writePltHeader(buf);
  buf += IBTPltHeaderSize;

  const uint8_t inst[] = {
      0xf3, 0x0f, 0x1e, 0xfb,    // endbr32
      0x68, 0,    0,    0,    0, // pushl $reloc_offset
      0xe9, 0,    0,    0,    0, // jmpq .PLT0@PC
      0x66, 0x90,                // nop
  };

  for (size_t i = 0; i < numEntries; ++i) {
    memcpy(buf, inst, sizeof(inst));
    write32le(buf + 5, i * sizeof(object::ELF32LE::Rel));
    write32le(buf + 10, -pltHeaderSize - sizeof(inst) * i - 30);
    buf += sizeof(inst);
  }
}

namespace {
class RetpolinePic : public X86 {
public:
  RetpolinePic(Ctx &);
  void writeGotPlt(uint8_t *buf, const Symbol &s) const override;
  void writePltHeader(uint8_t *buf) const override;
  void writePlt(uint8_t *buf, const Symbol &sym,
                uint64_t pltEntryAddr) const override;
};

class RetpolineNoPic : public X86 {
public:
  RetpolineNoPic(Ctx &);
  void writeGotPlt(uint8_t *buf, const Symbol &s) const override;
  void writePltHeader(uint8_t *buf) const override;
  void writePlt(uint8_t *buf, const Symbol &sym,
                uint64_t pltEntryAddr) const override;
};
} // namespace

RetpolinePic::RetpolinePic(Ctx &ctx) : X86(ctx) {
  pltHeaderSize = 48;
  pltEntrySize = 32;
  ipltEntrySize = 32;
}

void RetpolinePic::writeGotPlt(uint8_t *buf, const Symbol &s) const {
  write32le(buf, s.getPltVA(ctx) + 17);
}

void RetpolinePic::writePltHeader(uint8_t *buf) const {
  const uint8_t insn[] = {
      0xff, 0xb3, 4,    0,    0,    0,          // 0:    pushl 4(%ebx)
      0x50,                                     // 6:    pushl %eax
      0x8b, 0x83, 8,    0,    0,    0,          // 7:    mov 8(%ebx), %eax
      0xe8, 0x0e, 0x00, 0x00, 0x00,             // d:    call next
      0xf3, 0x90,                               // 12: loop: pause
      0x0f, 0xae, 0xe8,                         // 14:   lfence
      0xeb, 0xf9,                               // 17:   jmp loop
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, // 19:   int3; .align 16
      0x89, 0x0c, 0x24,                         // 20: next: mov %ecx, (%esp)
      0x8b, 0x4c, 0x24, 0x04,                   // 23:   mov 0x4(%esp), %ecx
      0x89, 0x44, 0x24, 0x04,                   // 27:   mov %eax ,0x4(%esp)
      0x89, 0xc8,                               // 2b:   mov %ecx, %eax
      0x59,                                     // 2d:   pop %ecx
      0xc3,                                     // 2e:   ret
      0xcc,                                     // 2f:   int3; padding
  };
  memcpy(buf, insn, sizeof(insn));
}

void RetpolinePic::writePlt(uint8_t *buf, const Symbol &sym,
                            uint64_t pltEntryAddr) const {
  unsigned relOff = ctx.in.relaPlt->entsize * sym.getPltIdx(ctx);
  const uint8_t insn[] = {
      0x50,                            // pushl %eax
      0x8b, 0x83, 0,    0,    0,    0, // mov foo@GOT(%ebx), %eax
      0xe8, 0,    0,    0,    0,       // call plt+0x20
      0xe9, 0,    0,    0,    0,       // jmp plt+0x12
      0x68, 0,    0,    0,    0,       // pushl $reloc_offset
      0xe9, 0,    0,    0,    0,       // jmp plt+0
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc,    // int3; padding
  };
  memcpy(buf, insn, sizeof(insn));

  uint32_t ebx = ctx.in.gotPlt->getVA();
  unsigned off = pltEntryAddr - ctx.in.plt->getVA();
  write32le(buf + 3, sym.getGotPltVA(ctx) - ebx);
  write32le(buf + 8, -off - 12 + 32);
  write32le(buf + 13, -off - 17 + 18);
  write32le(buf + 18, relOff);
  write32le(buf + 23, -off - 27);
}

RetpolineNoPic::RetpolineNoPic(Ctx &ctx) : X86(ctx) {
  pltHeaderSize = 48;
  pltEntrySize = 32;
  ipltEntrySize = 32;
}

void RetpolineNoPic::writeGotPlt(uint8_t *buf, const Symbol &s) const {
  write32le(buf, s.getPltVA(ctx) + 16);
}

void RetpolineNoPic::writePltHeader(uint8_t *buf) const {
  const uint8_t insn[] = {
      0xff, 0x35, 0,    0,    0,    0, // 0:    pushl GOTPLT+4
      0x50,                            // 6:    pushl %eax
      0xa1, 0,    0,    0,    0,       // 7:    mov GOTPLT+8, %eax
      0xe8, 0x0f, 0x00, 0x00, 0x00,    // c:    call next
      0xf3, 0x90,                      // 11: loop: pause
      0x0f, 0xae, 0xe8,                // 13:   lfence
      0xeb, 0xf9,                      // 16:   jmp loop
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc,    // 18:   int3
      0xcc, 0xcc, 0xcc,                // 1f:   int3; .align 16
      0x89, 0x0c, 0x24,                // 20: next: mov %ecx, (%esp)
      0x8b, 0x4c, 0x24, 0x04,          // 23:   mov 0x4(%esp), %ecx
      0x89, 0x44, 0x24, 0x04,          // 27:   mov %eax ,0x4(%esp)
      0x89, 0xc8,                      // 2b:   mov %ecx, %eax
      0x59,                            // 2d:   pop %ecx
      0xc3,                            // 2e:   ret
      0xcc,                            // 2f:   int3; padding
  };
  memcpy(buf, insn, sizeof(insn));

  uint32_t gotPlt = ctx.in.gotPlt->getVA();
  write32le(buf + 2, gotPlt + 4);
  write32le(buf + 8, gotPlt + 8);
}

void RetpolineNoPic::writePlt(uint8_t *buf, const Symbol &sym,
                              uint64_t pltEntryAddr) const {
  unsigned relOff = ctx.in.relaPlt->entsize * sym.getPltIdx(ctx);
  const uint8_t insn[] = {
      0x50,                         // 0:  pushl %eax
      0xa1, 0,    0,    0,    0,    // 1:  mov foo_in_GOT, %eax
      0xe8, 0,    0,    0,    0,    // 6:  call plt+0x20
      0xe9, 0,    0,    0,    0,    // b:  jmp plt+0x11
      0x68, 0,    0,    0,    0,    // 10: pushl $reloc_offset
      0xe9, 0,    0,    0,    0,    // 15: jmp plt+0
      0xcc, 0xcc, 0xcc, 0xcc, 0xcc, // 1a: int3; padding
      0xcc,                         // 1f: int3; padding
  };
  memcpy(buf, insn, sizeof(insn));

  unsigned off = pltEntryAddr - ctx.in.plt->getVA();
  write32le(buf + 2, sym.getGotPltVA(ctx));
  write32le(buf + 7, -off - 11 + 32);
  write32le(buf + 12, -off - 16 + 17);
  write32le(buf + 17, relOff);
  write32le(buf + 22, -off - 26);
}

void elf::setX86TargetInfo(Ctx &ctx) {
  if (ctx.arg.zRetpolineplt) {
    if (ctx.arg.isPic)
      ctx.target.reset(new RetpolinePic(ctx));
    else
      ctx.target.reset(new RetpolineNoPic(ctx));
    return;
  }

  if (ctx.arg.andFeatures & GNU_PROPERTY_X86_FEATURE_1_IBT)
    ctx.target.reset(new IntelIBT(ctx));
  else
    ctx.target.reset(new X86(ctx));
}
