//===- IA16CodeBanks.cpp - IA-16 real-mode code placement
//------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This opt-in pass runs after GC and script matching, before input-section
// finalization. It preserves atomic input sections and cumulative relocation
// order. Near edges reserve components in one bank; far edges do not constrain
// placement. No compiler ABI or driver default is changed.
//
//===----------------------------------------------------------------------===//

#include "IA16CodeBanks.h"
#include "Config.h"
#include "InputFiles.h"
#include "InputSection.h"
#include "LinkerScript.h"
#include "OutputSections.h"
#include "Relocations.h"
#include "SymbolTable.h"
#include "Symbols.h"
#include "Target.h"
#include "lld/Common/CommonLinkerContext.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/Support/FormatVariadic.h"
#include "llvm/Support/MathExtras.h"
#include <algorithm>
#include <cstdint>
#include <limits>

using namespace llvm;
using namespace llvm::ELF;
using namespace llvm::object;
using namespace lld;
using namespace lld::elf;

namespace {
constexpr uint64_t bankLimit = 0x10000;

bool executable(const InputSectionBase *s) {
  return s && s->isLive() &&
         (s->flags & (SHF_ALLOC | SHF_EXECINSTR)) ==
             (SHF_ALLOC | SHF_EXECINSTR);
}

struct Node {
  InputSection *sec;
  OutputSection *pin;
  size_t root;
};

struct Component {
  SmallVector<InputSection *, 0> members;
  OutputSection *pin = nullptr;
  size_t ordinal;
  uint64_t extent = 0;
  uint32_t alignment = 1;
};

// Input alignment is a power of two. Bound operands before aligning so all
// capacity arithmetic is checked and independent of host integer width.
std::optional<uint64_t> append(uint64_t used, const InputSection *sec) {
  uint64_t size = sec->getSize();
  if (used > bankLimit || size > bankLimit || sec->addralign > bankLimit)
    return std::nullopt;
  uint64_t end = alignTo(used, sec->addralign) + size;
  return end <= bankLimit ? std::optional<uint64_t>(end) : std::nullopt;
}

std::optional<uint64_t> append(uint64_t used, const Component &c) {
  for (InputSection *sec : c.members) {
    auto next = append(used, sec);
    if (!next)
      return std::nullopt;
    used = *next;
  }
  return used;
}

// A single full-section function owner is the deliberately conservative input
// contract. Aliases with the same extent do not create a second owner.
bool functionSection(InputSection *sec) {
  Defined *owner = nullptr;
  for (Symbol *sym : sec->file->getSymbols()) {
    auto *d = dyn_cast<Defined>(sym);
    if (!d || d->section != sec || d->type != STT_FUNC)
      continue;
    if (d->value != 0 || d->size != sec->getSize())
      return false;
    if (sec->name == (".text." + d->getName()).str() ||
        sec->name == (".fartext." + d->getName()).str()) {
      if (owner && owner != d)
        return false;
      owner = d;
    }
  }
  return owner != nullptr;
}

struct RawReloc {
  uint64_t offset;
  RelType type;
  Symbol *sym;
  int64_t addend;
};

// i386 relocations normally modify a four-byte field. Account for every
// supported narrower IA-16 field, the descriptor's eight-byte field and NONE.
// A field beginning before a code expression can overlap it just as a field
// beginning inside it can; relocation starts alone are not an ownership proof.
uint32_t relocationWidth(RelType type) {
  switch (type) {
  case R_386_NONE:
    return 0;
  case R_386_8:
  case R_386_PC8:
  case R_386_HUGE8:
    return 1;
  case R_386_16:
  case R_386_PC16:
  case R_386_SEG16:
  case R_386_SUB16:
  case R_386_OFF16:
  case R_386_SEL16:
  case R_386_CODEOFF16:
  case R_386_CODESEG16:
    return 2;
  case R_386_TLS_DESC:
    return 8;
  default:
    return 4;
  }
}
} // namespace

void elf::createIA16CodeBanks(Ctx &ctx) {
  LinkerScript &script = *ctx.script;
  if (ctx.arg.ekind != ELF32LEKind || ctx.arg.emachine != EM_386 ||
      ctx.arg.relocatable || ctx.arg.shared || ctx.arg.pie ||
      ctx.arg.icf != ICFLevel::None || !ctx.bitcodeFiles.empty() ||
      !ctx.sharedFiles.empty() || !ctx.arg.symbolOrderingFile.empty() ||
      !ctx.arg.shuffleSections.empty() || ctx.arg.bpStartupFunctionSort ||
      !ctx.arg.bpCompressionSortSpecs.empty() ||
      ctx.arg.sortSection != SortSectionPolicy::Default) {
    Err(ctx) << "--ia16-auto-code-banks requires a non-LTO static IA-16 "
                "real-mode final link with ICF and section sorting disabled";
    return;
  }
  DenseSet<const InputFile *> conservativeModeFiles;
  for (ELFFileBase *file : ctx.objectFiles) {
    if (file->ia16AbiVersion.empty() ||
        file->ia16ProtectedMode.value_or(false) ||
        (!file->ia16ProtectedMode &&
         !file->ia16RuntimeIdentity.starts_with("IA16-RT:1;"))) {
      Err(ctx) << file
               << ": --ia16-auto-code-banks requires IA-16 ABI "
                  "and real-mode notes on every object, or a matching DOS "
                  "runtime identity with executable sections pinned";
    } else if (!file->ia16ProtectedMode) {
      // Maintained startup and assembly builtins carry ABI/runtime identity
      // but predate the mode note. Driver validation has checked ABI/runtime
      // consistency, and the model is checked below against the script pool.
      // Do not infer movable compiler-shaped code from the absent mode note.
      conservativeModeFiles.insert(file);
    }
  }

  SymbolAssignment *marker = nullptr;
  StringRef model;
  OutputSection *primary = nullptr;
  OutputSection *explicitFar = nullptr;
  DenseSet<InputSectionBase *> movable;
  DenseSet<InputSectionBase *> assigned;
  for (SectionCommand *cmd : script.sectionCommands) {
    if (auto *a = dyn_cast<SymbolAssignment>(cmd)) {
      StringRef name = a->name;
      if (name.consume_front("__ia16_auto_code_bank_pool_")) {
        if (marker || (name != "medium" && name != "large" && name != "huge"))
          Err(ctx) << "invalid or duplicate IA-16 automatic code-bank marker";
        marker = a;
        model = name;
      }
      continue;
    }
    auto *desc = dyn_cast<OutputDesc>(cmd);
    if (!desc) {
      Err(ctx) << "--ia16-auto-code-banks does not support section classes";
      continue;
    }
    OutputSection &out = desc->osec;
    if (out.addrExpr || out.alignExpr || out.subalignExpr || out.lmaExpr ||
        out.inOverlay)
      Err(ctx) << "--ia16-auto-code-banks does not support fixed-address, "
                  "ALIGN, SUBALIGN, LMA or OVERLAY output sections";
    if (out.name.starts_with(".ia16.code."))
      Err(ctx) << "output section name " << out.name
               << " is reserved for IA-16 automatic code banks";
    if (out.name == ".text") {
      if (primary || marker)
        Err(ctx)
            << "IA-16 automatic bank marker must follow the single .text pool";
      primary = &out;
    }
    if (out.name == ".fartext") {
      if (explicitFar || !marker)
        Err(ctx) << "IA-16 automatic bank marker must precede the single "
                    ".fartext pool";
      explicitFar = &out;
    }
    for (SectionCommand *inner : out.commands) {
      auto *isd = dyn_cast<InputSectionDescription>(inner);
      if (!isd)
        continue;
      bool pool = (&out == primary || &out == explicitFar) &&
                  isd->matchesAllFiles() && !isd->withFlags &&
                  !isd->withoutFlags &&
                  !llvm::is_contained(script.keptSections, isd);
      for (const SectionPattern &p : isd->sectionPatterns) {
        if (p.sortInner != SortSectionPolicy::Default ||
            p.sortOuter != SortSectionPolicy::Default)
          Err(ctx) << "--ia16-auto-code-banks does not support SORT";
        pool &= p.ia16CodePoolPattern;
      }
      for (InputSectionBase *sec : isd->sectionBases) {
        if (!assigned.insert(sec).second)
          Err(ctx) << sec << ": input section assigned to two output parents";
        if (pool && executable(sec) && sec->name != ".text" &&
            sec->name != ".fartext" && !script.shouldKeep(sec))
          movable.insert(sec);
      }
    }
    bool hasCode = llvm::any_of(out.commands, [](SectionCommand *inner) {
      auto *isd = dyn_cast<InputSectionDescription>(inner);
      return isd && llvm::any_of(isd->sectionBases, executable);
    });
    if ((hasCode || &out == primary || &out == explicitFar) &&
        llvm::any_of(out.commands, [](SectionCommand *inner) {
          auto *isd = dyn_cast<InputSectionDescription>(inner);
          return isd &&
                 llvm::any_of(isd->sectionBases, [](InputSectionBase *s) {
                   return s->isLive() && !executable(s);
                 });
        }))
      Err(ctx) << "--ia16-auto-code-banks does not support mixed executable "
                  "and nonexecutable code-bank inputs: "
               << out.name;
    if (hasCode && llvm::any_of(out.commands, [](SectionCommand *inner) {
          return !isa<InputSectionDescription>(inner);
        }))
      Err(ctx) << "--ia16-auto-code-banks requires pure input-section code "
                  "descriptions; symbols and BYTE commands inside code are "
                  "unsupported";
  }
  if (!marker || !primary || !explicitFar || !script.memoryRegions.empty() ||
      !script.phdrsCommands.empty() || !script.insertCommands.empty() ||
      !script.overwriteSections.empty()) {
    Err(ctx)
        << "--ia16-auto-code-banks requires a marked medium, large or huge "
           "IA-16 script without MEMORY, PHDRS, INSERT or OVERWRITE_SECTIONS";
  }
  for (ELFFileBase *file : ctx.objectFiles)
    if (!file->ia16RuntimeIdentity.empty() &&
        !file->ia16RuntimeIdentity.ends_with(("model=" + model).str()))
      Err(ctx) << file
               << ": IA-16 runtime model does not match automatic bank pool "
               << model;
  if (errCount(ctx))
    return;

  SmallVector<Node, 0> nodes;
  DenseMap<InputSectionBase *, size_t> index;
  Symbol *entry = ctx.symtab->find(ctx.arg.entry);
  InputSectionBase *entrySec = nullptr;
  if (auto *d = dyn_cast_or_null<Defined>(entry))
    entrySec = dyn_cast_or_null<InputSectionBase>(d->section);
  // Input traversal, not paths or unordered-map traversal, supplies every tie
  // break, including duplicate archive member identities.
  for (InputSectionBase *base : ctx.inputSections) {
    if (!executable(base))
      continue;
    auto *sec = dyn_cast<InputSection>(base);
    if (!sec || !sec->file || sec->type != SHT_PROGBITS) {
      Err(ctx) << base
               << ": unsupported executable section for automatic banking";
      continue;
    }
    if (sec->getSize() > bankLimit) {
      Err(ctx) << sec << ": unsplittable IA-16 executable input section is "
               << sec->getSize()
               << " bytes; limit is 65536; compile with "
                  "-ffunction-sections or split the function/object";
    }
    if (sec->addralign > bankLimit)
      Err(ctx) << sec << ": IA-16 bank alignment exceeds 65536";
    bool move = movable.contains(sec) && sec != entrySec &&
                !conservativeModeFiles.contains(sec->file);
    if (move && !functionSection(sec))
      Err(ctx) << sec
               << ": unsupported movable executable section; expected "
                  "one full-section STT_FUNC with matching .text.<symbol> or "
                  ".fartext.<symbol> name";
    index[sec] = nodes.size();
    nodes.push_back(
        {sec, move ? nullptr : sec->getOutputSection(), nodes.size()});
  }
  if (errCount(ctx))
    return;
  auto root = [&](size_t n) {
    while (nodes[n].root != n) {
      nodes[n].root = nodes[nodes[n].root].root;
      n = nodes[n].root;
    }
    return n;
  };
  auto join = [&](size_t a, size_t b) {
    a = root(a);
    b = root(b);
    if (a != b)
      nodes[std::max(a, b)].root = std::min(a, b);
  };
  auto targetIndex = [&](InputSection *source,
                         const RawReloc &r) -> std::optional<size_t> {
    auto *d = dyn_cast<Defined>(r.sym);
    auto *sec = d ? dyn_cast_or_null<InputSectionBase>(d->section) : nullptr;
    auto it = index.find(sec);
    if (it == index.end()) {
      Err(ctx) << source
               << ": IA-16 code relocation requires a live owned "
                  "executable target: "
               << r.sym->getName();
      return std::nullopt;
    }
    return it->second;
  };
  auto validateTargetAddend = [&](InputSection *source, const RawReloc &r,
                                  size_t target) {
    auto *d = cast<Defined>(r.sym);
    uint64_t size = nodes[target].sec->getSize();
    // Resolve S+A without unsigned wrap or negating INT64_MIN. Banking may
    // constrain only the section whose ownership was established above.
    bool valid;
    if (r.addend >= 0)
      valid = d->value < size && uint64_t(r.addend) < size - d->value;
    else {
      uint64_t magnitude = uint64_t(-(r.addend + 1)) + 1;
      valid = d->value >= magnitude && d->value - magnitude < size;
    }
    if (!valid)
      Err(ctx) << source << ": IA-16 code expression effective target "
               << r.sym->getName() << " + " << r.addend
               << " is outside its owned executable input section";
  };
  // Read raw relocations in their original cumulative order. Relocation
  // scanning/relaxation has not run yet; never sort these records.
  for (InputSectionBase *base : ctx.inputSections) {
    auto *sec = dyn_cast<InputSection>(base);
    if (!sec || !sec->isLive() || !(sec->flags & SHF_ALLOC) || !sec->file)
      continue;
    SmallVector<RawReloc, 0> rels;
    auto read = [&](auto raw, bool implicit) {
      for (const auto &r : raw) {
        RelType type = r.getType(false);
        int64_t addend = getAddend<ELF32LE>(r);
        if (implicit && type == R_386_16) {
          if (r.r_offset > sec->content().size() ||
              2 > sec->content().size() - r.r_offset)
            Err(ctx) << sec
                     << ": IA-16 code expression needs an initialized "
                        "two-byte addend field";
          else
            addend = ctx.target->getImplicitAddend(
                sec->content().data() + r.r_offset, type);
        }
        rels.push_back({r.r_offset, type,
                        &sec->getFile<ELF32LE>()->getSymbol(r.getSymbol(false)),
                        addend});
      }
    };
    const auto raw = sec->relsOrRelas<ELF32LE>();
    read(raw.rels, true);
    read(raw.relas, false);
    read(raw.crels, false);
    auto baseRel = [](const RawReloc &r, RelType type) {
      return r.type == type && r.sym->getName() == "__ia16_code_base";
    };
    auto overlap = [&](size_t begin, size_t count, uint64_t width) {
      uint64_t offset = rels[begin].offset;
      if (offset > sec->getSize() || width > sec->getSize() - offset) {
        Err(ctx) << sec
                 << ": IA-16 code expression extends outside input section";
        return;
      }
      for (size_t j = 0; j != rels.size(); ++j) {
        uint32_t otherWidth = relocationWidth(rels[j].type);
        // Subtraction avoids overflow in an untrusted relocation's end.
        bool intersects =
            otherWidth &&
            (rels[j].offset >= offset ? rels[j].offset - offset < width
                                      : offset - rels[j].offset < otherWidth);
        if ((j < begin || j >= begin + count) && intersects)
          Err(ctx) << sec << ": ambiguous overlapping IA-16 code expression";
      }
    };
    for (size_t i = 0; i != rels.size(); ++i) {
      const RawReloc &r = rels[i];
      if (r.type == R_386_NONE)
        continue;
      if (r.type == R_386_16 && i + 1 < rels.size() &&
          rels[i + 1].offset == r.offset && baseRel(rels[i + 1], R_386_SUB16)) {
        auto target = targetIndex(sec, r);
        if (target)
          validateTargetAddend(sec, r, *target);
        if (i + 2 < rels.size() && rels[i + 2].offset == r.offset + 2 &&
            baseRel(rels[i + 2], R_386_SEG16)) {
          overlap(i, 3, 4);
          i += 2;
        } else {
          overlap(i, 2, 2);
          if (!executable(sec))
            Err(ctx) << sec
                     << ": AS4 near-code expression in data is unsupported "
                        "by automatic banking";
          else if (target) {
            for (size_t n : {*target, index.lookup(sec)}) {
              if (nodes[n].pin && nodes[n].pin != primary)
                Err(ctx) << nodes[n].sec
                         << ": AS4 primary-bank constraint "
                            "conflicts with explicit code placement";
              else
                nodes[n].pin = primary;
            }
            join(index.lookup(sec), *target);
          }
          ++i;
        }
        continue;
      }
      if (r.type == R_386_PC16 || r.type == R_386_PC8) {
        auto target = targetIndex(sec, r);
        if (!executable(sec))
          Err(ctx) << sec
                   << ": near-code PC relocation outside executable code";
        else if (target)
          join(index.lookup(sec), *target);
        continue;
      }
      if (r.type == R_386_CODEOFF16 || r.type == R_386_CODESEG16) {
        targetIndex(sec, r);
        overlap(i, 1, 2);
        continue;
      }
      auto *d = dyn_cast<Defined>(r.sym);
      if ((d &&
           index.contains(dyn_cast_or_null<InputSectionBase>(d->section))) ||
          baseRel(r, R_386_SUB16) || baseRel(r, R_386_SEG16))
        Err(ctx) << sec << ": unsupported or malformed IA-16 code relocation "
                 << r.type << " against " << r.sym->getName();
    }
  }
  if (errCount(ctx))
    return;

  SmallVector<Component, 0> components;
  DenseMap<size_t, size_t> componentIndex;
  for (size_t i = 0; i != nodes.size(); ++i) {
    size_t leader = root(i);
    auto [it, inserted] = componentIndex.try_emplace(leader, components.size());
    if (inserted)
      components.push_back({{}, nullptr, i});
    Component &c = components[it->second];
    c.members.push_back(nodes[i].sec);
    c.alignment = std::max(c.alignment, nodes[i].sec->addralign);
    if (nodes[i].pin) {
      if (c.pin && c.pin != nodes[i].pin)
        Err(ctx) << nodes[i].sec
                 << ": near-connected IA-16 component has "
                    "incompatible explicit bank placements";
      c.pin = nodes[i].pin;
    }
  }
  for (Component &c : components) {
    auto extent = append(0, c);
    if (!extent) {
      auto diag = Err(ctx);
      uint64_t total = 0;
      bool overflow = false;
      for (InputSection *sec : c.members) {
        uint64_t max = std::numeric_limits<uint64_t>::max();
        if (total > max - (sec->addralign - 1)) {
          overflow = true;
          break;
        }
        total = alignTo(total, sec->addralign);
        if (sec->getSize() > max - total) {
          overflow = true;
          break;
        }
        total += sec->getSize();
      }
      diag << "IA-16 near-connected component exceeds one 65536-byte bank: "
           << (overflow ? "extent overflows uint64_t"
                        : (Twine(total) + " bytes including alignment").str());
      for (InputSection *sec : c.members)
        diag << "\n>>> " << sec << " (" << sec->getSize() << " bytes)";
    } else {
      c.extent = *extent;
    }
  }
  if (errCount(ctx))
    return;

  struct Bank {
    OutputSection *out;
    uint64_t used = 0;
    SmallVector<InputSection *, 0> members;
  };
  SmallVector<Bank, 0> banks;
  banks.push_back({primary, 0, {}});
  // Reserve pinned components first. Their script parents and the relative
  // order of explicitly selected sections remain authoritative.
  for (Component &c : components) {
    if (!c.pin)
      continue;
    auto it =
        llvm::find_if(banks, [&](const Bank &b) { return b.out == c.pin; });
    if (it == banks.end()) {
      banks.push_back({c.pin, 0, {}});
      it = std::prev(banks.end());
    }
  }
  DenseSet<InputSection *> reserved;
  auto reserve = [&](Bank &bank, InputSection *sec) {
    if (!reserved.insert(sec).second)
      return;
    auto end = append(bank.used, sec);
    if (!end) {
      Err(ctx) << sec << ": pinned IA-16 code bank " << bank.out->name
               << " exceeds 65536 bytes including alignment";
      return;
    }
    bank.used = *end;
    bank.members.push_back(sec);
  };
  for (Bank &bank : banks) {
    for (SectionCommand *inner : bank.out->commands)
      if (auto *isd = dyn_cast<InputSectionDescription>(inner))
        for (InputSectionBase *base : isd->sectionBases) {
          auto it = index.find(base);
          if (it != index.end() && nodes[it->second].pin == bank.out)
            reserve(bank, nodes[it->second].sec);
        }
    for (const Component &c : components)
      if (c.pin == bank.out)
        for (InputSection *sec : c.members)
          reserve(bank, sec);
  }
  if (errCount(ctx))
    return;
  SmallVector<Component *, 0> order;
  for (Component &c : components)
    if (!c.pin)
      order.push_back(&c);
  llvm::stable_sort(order, [](const Component *a, const Component *b) {
    return a->extent != b->extent ? a->extent > b->extent
                                  : a->ordinal < b->ordinal;
  });
  SmallVector<SectionCommand *, 0> synthesized;
  uint32_t bankNumber = 0;
  for (Component *c : order) {
    // .fartext and other explicit parents reserve capacity but never become
    // heuristic bins. Automatic bank indices follow the primary .text bank.
    auto it = llvm::find_if(banks, [&](const Bank &b) {
      return (b.out == primary || b.out->name.starts_with(".ia16.code.")) &&
             append(b.used, *c).has_value();
    });
    if (it == banks.end()) {
      if (++bankNumber >= 0x10000) {
        Err(ctx) << "IA-16 automatic layout failed: bank pool exhausts the "
                    "20-bit real-mode image; try manual layout";
        return;
      }
      StringRef name =
          ctx.saver.save(formatv(".ia16.code.{0:04}", bankNumber).str());
      auto *desc =
          make<OutputDesc>(ctx, name, SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR);
      desc->osec.alignExpr = [] { return ExprValue(16); };
      synthesized.push_back(desc);
      banks.push_back({&desc->osec, 0, {}});
      it = std::prev(banks.end());
    }
    it->used = *append(it->used, *c);
    llvm::append_range(it->members, c->members);
  }

  // Remove each participating section from its old list before reparenting.
  // Empty descriptions are harmless and retain the original script topology.
  for (SectionCommand *cmd : script.sectionCommands)
    if (auto *desc = dyn_cast<OutputDesc>(cmd))
      for (SectionCommand *inner : desc->osec.commands)
        if (auto *isd = dyn_cast<InputSectionDescription>(inner))
          llvm::erase_if(isd->sectionBases, [&](InputSectionBase *s) {
            return index.contains(s);
          });
  for (Bank &b : banks) {
    for (InputSection *s : b.members) {
      s->parent = nullptr;
      b.out->recordSection(s);
      b.out->addralign = std::max(b.out->addralign, s->addralign);
    }
    // Aligning the output base to all member alignments makes the capacity
    // calculation at offset zero agree with final address assignment.
    uint32_t alignment = std::max(uint32_t(16), b.out->addralign);
    b.out->alignExpr = [alignment] { return ExprValue(alignment); };
  }
  // The compatibility base assignments precede the output descriptors. Their
  // values must include any stronger bank alignment introduced by members.
  for (SectionCommand *cmd : script.sectionCommands)
    if (auto *a = dyn_cast<SymbolAssignment>(cmd)) {
      OutputSection *out = a->name == "__ia16_code_base"       ? primary
                           : a->name == "__ia16_far_code_base" ? explicitFar
                                                               : nullptr;
      if (out) {
        uint32_t alignment = std::max(uint32_t(16), out->addralign);
        Expr old = a->expression;
        a->expression = [old, alignment] {
          return ExprValue(alignTo(old().getValue(), alignment));
        };
      }
    }
  auto position = llvm::find(script.sectionCommands, marker);
  script.sectionCommands.insert(position, synthesized.begin(),
                                synthesized.end());
  // --emit-relocs orphan assignment happened before the bank pass, when all
  // .text.* sources still shared .text. Regroup their retained relocation
  // inputs by the final source parent; each sh_info must identify the bank
  // containing every relocated field, not merely the first original source.
  if (ctx.arg.copyRelocs) {
    SmallVector<InputSection *, 0> retained;
    DenseSet<InputSectionBase *> retainedSet;
    for (InputSectionBase *base : ctx.inputSections) {
      auto *rel = dyn_cast<InputSection>(base);
      if (!rel || isa<SyntheticSection>(rel) || !rel->parent ||
          !isStaticRelSecType(rel->type))
        continue;
      InputSectionBase *source = rel->getRelocatedSection();
      if (source && index.contains(source)) {
        retained.push_back(rel);
        retainedSet.insert(rel);
      }
    }
    for (SectionCommand *cmd : script.sectionCommands)
      if (auto *desc = dyn_cast<OutputDesc>(cmd))
        for (SectionCommand *inner : desc->osec.commands)
          if (auto *isd = dyn_cast<InputSectionDescription>(inner))
            llvm::erase_if(isd->sectionBases, [&](InputSectionBase *s) {
              return retainedSet.contains(s);
            });
    for (InputSection *rel : retained) {
      OutputSection *source = rel->getRelocatedSection()->getOutputSection();
      if (!source->relocationSection) {
        StringRef prefix = rel->type == SHT_CREL   ? ".crel"
                           : rel->type == SHT_RELA ? ".rela"
                                                   : ".rel";
        StringRef name = ctx.saver.save(Twine(prefix) + source->name);
        auto *desc =
            script.createOutputSection(name, "<IA-16 code-bank relocations>");
        source->relocationSection = &desc->osec;
        script.sectionCommands.push_back(desc);
      }
      rel->parent = nullptr;
      source->relocationSection->recordSection(rel);
    }
  }
  uint32_t sectionIndex = 0;
  for (SectionCommand *cmd : script.sectionCommands)
    if (auto *desc = dyn_cast<OutputDesc>(cmd))
      desc->osec.sectionIndex = sectionIndex++;
}

void elf::checkIA16CodeBanks(Ctx &ctx) {
  for (OutputSection *out : ctx.outputSections) {
    if (!(out->flags & SHF_ALLOC))
      continue;
    if (out->addr > 0x100000 || out->size > 0x100000 - out->addr)
      Err(ctx) << "IA-16 image exceeds the 20-bit real-mode address space: "
               << out->name;
    if (!(out->flags & SHF_EXECINSTR))
      continue;
    if (out->addr & 15)
      Err(ctx) << "IA-16 code bank is not paragraph aligned: " << out->name;
    if (out->size > bankLimit)
      Err(ctx) << "IA-16 code bank exceeds 65536 bytes: " << out->name;
  }
}
