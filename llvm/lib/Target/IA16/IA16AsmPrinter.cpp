//===-- IA16AsmPrinter.cpp - IA-16 machine instruction printer -----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/X86MCTargetDesc.h"
#include "TargetInfo/IA16TargetInfo.h"
#include "llvm-c/Visibility.h"
#include "llvm/Analysis/ConstantFolding.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/IA16ABI.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Target/TargetMachine.h"

using namespace llvm;

namespace {
class IA16AsmPrinter final : public AsmPrinter {
  bool EmittingGlobalInitializer = false;
  bool ProtectedMode = false;
  bool LinearHuge = false;

  void emitHugeObjectNote(const GlobalValue *GV) {
    // Preserve the per-object address space independently of the model:
    // large and near-data programs may contain explicitly huge objects.
    MCSection *Current = OutStreamer->getCurrentSectionOnly();
    OutStreamer->switchSection(
        OutContext.getELFSection(".note.ia16.abi", ELF::SHT_NOTE, /*Flags=*/0));
    std::string Descriptor = "IA16-HUGE:" + getSymbol(GV)->getName().str();
    emitAlignment(Align(4));
    OutStreamer->emitInt32(5);
    OutStreamer->emitInt32(Descriptor.size() + 1);
    OutStreamer->emitInt32(4);
    OutStreamer->emitBytes(StringRef("IA16", 5));
    emitAlignment(Align(4));
    OutStreamer->emitBytes(Descriptor);
    OutStreamer->emitInt8(0);
    emitAlignment(Align(4));
    OutStreamer->switchSection(Current);
  }

  // Constant folding cannot erase the arithmetic width on either side of an
  // addrspacecast. Evaluate absolute expressions from the leaves outward.
  bool protectedAbsolute(const Constant *C, uint32_t &Bits,
                         unsigned &ImplicitSegment) const {
    if (isa<ConstantPointerNull>(C)) {
      Bits = 0;
      ImplicitSegment = 0;
      return true;
    }
    const auto *CE = dyn_cast<ConstantExpr>(C);
    if (!CE)
      return false;
    unsigned AS = C->getType()->getPointerAddressSpace();
    if (CE->getOpcode() == Instruction::IntToPtr) {
      const auto *I = dyn_cast<ConstantInt>(CE->getOperand(0));
      if (!I)
        return false;
      Bits = I->getValue()
                 .zextOrTrunc(AS == 0 || AS == 3 ? 16 : 32)
                 .getZExtValue();
      ImplicitSegment = 0;
      return true;
    }
    if (!protectedAbsolute(CE->getOperand(0), Bits, ImplicitSegment))
      return false;
    if (const auto *GEP = dyn_cast<GEPOperator>(CE)) {
      APInt Delta(getDataLayout().getIndexTypeSizeInBits(GEP->getType()), 0);
      if (!GEP->accumulateConstantOffset(getDataLayout(), Delta))
        return false;
      uint32_t Sum = Bits + Delta.getSExtValue();
      Bits = AS == 2   ? Sum
             : AS == 1 ? (Bits & 0xffff0000) | (Sum & 0xffff)
                       : Sum & 0xffff;
      return true;
    }
    if (CE->getOpcode() != Instruction::AddrSpaceCast)
      return false;
    unsigned Src = CE->getOperand(0)->getType()->getPointerAddressSpace();
    if (Src >= 4 || AS >= 4)
      report_fatal_error(
          "IA-16 protected huge code/data conversion is unsupported");
    if (!Bits && !ImplicitSegment)
      return true;
    if (AS == 0 || AS == 3) {
      if (!(Bits & 0xffff) && Bits)
        report_fatal_error(
            "IA-16 protected huge endpoint cannot narrow to null");
      Bits &= 0xffff;
      ImplicitSegment = 0;
    } else if (Src == 0 || Src == 3) {
      // 1 denotes DS and 3 denotes SS, until the final link supplies its base.
      ImplicitSegment = Src == 3 ? 3 : 1;
    } else if (!ImplicitSegment && Src == 1 && AS == 2) {
      if (!(Bits >> 16) || (Bits & 0xf0000))
        report_fatal_error(
            "IA-16 protected huge AS1 selector is not canonical");
      Bits = ((Bits >> 16) << 12) + (Bits & 0xffff);
    } else if (!ImplicitSegment && Src == 2 && AS == 1) {
      Bits = ((Bits & 0xffff0000) << 4) | (Bits & 0xffff);
    }
    return true;
  }

  bool protectedSymbol(const Constant *C, const GlobalValue *&GV,
                       int64_t &Offset, bool &LogicalStage) const {
    if (const auto *Alias = dyn_cast<GlobalAlias>(C)) {
      if (Alias->isInterposable())
        report_fatal_error("IA-16 protected huge symbolic initializer uses an "
                           "interposable alias");
      return protectedSymbol(Alias->getAliasee(), GV, Offset, LogicalStage);
    }
    if ((GV = dyn_cast<GlobalValue>(C))) {
      Offset = 0;
      return true;
    }
    const auto *CE = dyn_cast<ConstantExpr>(C);
    if (!CE)
      return false;
    if (CE->getOpcode() == Instruction::AddrSpaceCast) {
      if (!protectedSymbol(CE->getOperand(0), GV, Offset, LogicalStage))
        return false;
      unsigned Src = CE->getOperand(0)->getType()->getPointerAddressSpace();
      unsigned Dst = CE->getType()->getPointerAddressSpace();
      if ((Src == 0 || Src == 1) && Dst == 2 && !LogicalStage)
        Offset = static_cast<uint16_t>(Offset);
      return true;
    }
    const auto *GEP = dyn_cast<GEPOperator>(CE);
    if (!GEP || !protectedSymbol(CE->getOperand(0), GV, Offset, LogicalStage))
      return false;
    APInt Delta(getDataLayout().getIndexTypeSizeInBits(GEP->getType()), 0);
    if (!GEP->accumulateConstantOffset(getDataLayout(), Delta))
      return false;
    if (Delta.getBitWidth() == 16 && LogicalStage && !Delta.isZero())
      report_fatal_error("IA-16 protected huge symbolic initializer narrows "
                         "after logical pointer arithmetic");
    Offset += Delta.getSExtValue();
    if (Delta.getBitWidth() == 32 && !Delta.isZero())
      LogicalStage = true;
    // Before widening, an in-object offset is nonnegative and fits 16 bits.
    // Do not infer an extern object's size from its local declaration.
    if (Delta.getBitWidth() == 16 && !LogicalStage)
      Offset = static_cast<uint16_t>(Offset);
    return true;
  }

public:
  IA16AsmPrinter(TargetMachine &TM, std::unique_ptr<MCStreamer> Streamer)
      : AsmPrinter(TM, std::move(Streamer), ID) {}

  StringRef getPassName() const override { return "IA-16 Assembly Printer"; }

  void emitGlobalVariable(const GlobalVariable *GV,
                          MaybeAlign AlignmentGranule) override {
    if (GV->getAddressSpace() == 2 && !GV->isDeclaration())
      emitHugeObjectNote(GV);
    // lowerConstant also handles aliases and ifuncs, which are assignments
    // rather than initializer bytes and must not acquire reloc directives.
    bool WasEmittingGlobalInitializer = EmittingGlobalInitializer;
    EmittingGlobalInitializer = true;
    AsmPrinter::emitGlobalVariable(GV, AlignmentGranule);
    EmittingGlobalInitializer = WasEmittingGlobalInitializer;
  }

  const MCExpr *lowerConstant(const Constant *CV, const Constant *BaseCV,
                              uint64_t Offset) override {
    // An absolute huge pointer's integer observation has the same normalized
    // bits, including when ptrtoint zero-extends them into a wider integer.
    // Only the absolute branch below uses this unwrapped operand; symbolic
    // relocation handling continues to inspect the original constant.
    const Constant *HugeCV = CV;
    if (auto *CE = dyn_cast<ConstantExpr>(CV);
        CE && (CE->getOpcode() == Instruction::PtrToInt ||
               CE->getOpcode() == Instruction::PtrToAddr))
      HugeCV = CE->getOperand(0);
    if (!LinearHuge && EmittingGlobalInitializer &&
        HugeCV->getType()->isPointerTy() &&
        HugeCV->getType()->getPointerAddressSpace() == 2) {
      // Absolute huge addresses need normalization even in tiny model, where
      // they require no loader relocation. Symbolic pointers follow below.
      APInt ByteOffset(32, 0);
      const Value *Base = HugeCV->stripAndAccumulateConstantOffsets(
          getDataLayout(), ByteOffset, /*AllowNonInbounds=*/true);
      uint64_t Encoded = 0;
      bool IsAbsolute = isa<ConstantPointerNull>(Base);
      if (auto *CE = dyn_cast<ConstantExpr>(Base);
          CE && CE->getOpcode() == Instruction::IntToPtr)
        if (auto *Bits = dyn_cast<ConstantInt>(CE->getOperand(0))) {
          // inttoptr truncates or zero-extends before interpreting the bits.
          Encoded = Bits->getValue().zextOrTrunc(32).getZExtValue();
          IsAbsolute = true;
        }
      if (IsAbsolute) {
        int64_t Linear = (Encoded >> 16) * 16 + (Encoded & 0xffff) +
                         ByteOffset.getSExtValue();
        if (Linear < 0 || Linear > 0xfffff)
          report_fatal_error(
              "IA-16 huge initializer exceeds real-mode address range");
        return MCConstantExpr::create(((Linear >> 4) << 16) | (Linear & 15),
                                      OutContext);
      }
    }
    if (LinearHuge && EmittingGlobalInitializer &&
        HugeCV->getType()->isPointerTy() &&
        (HugeCV->getType()->getPointerAddressSpace() == 1 ||
         HugeCV->getType()->getPointerAddressSpace() == 2)) {
      unsigned AS = HugeCV->getType()->getPointerAddressSpace();
      uint32_t Bits;
      unsigned ImplicitSegment;
      if (protectedAbsolute(HugeCV, Bits, ImplicitSegment)) {
        if (AS == 2 && !ImplicitSegment && Bits &&
            (Bits < 0x10000 || Bits >= 0x10000000))
          report_fatal_error("IA-16 protected huge initializer exceeds logical "
                             "pointer domain");
        if (!ImplicitSegment || (CV->getType()->isIntegerTy() &&
                                 CV->getType()->getIntegerBitWidth() <= 16)) {
          if (CV->getType()->isIntegerTy() &&
              CV->getType()->getIntegerBitWidth() < 32)
            Bits &= (uint32_t(1) << CV->getType()->getIntegerBitWidth()) - 1;
          return MCConstantExpr::create(Bits, OutContext);
        }
        if (Bits == 0 || Bits > 0xffff)
          report_fatal_error("IA-16 protected huge near constructor exceeds "
                             "its implicit arena");
        MCSymbol *Here = OutContext.createTempSymbol();
        OutStreamer->emitLabel(Here);
        OutStreamer->emitRelocDirective(
            *MCSymbolRefExpr::create(Here, OutContext),
            AS == 1 ? "R_386_PFAR32" : "R_386_PHUGE32",
            MCSymbolRefExpr::create(
                OutContext.getOrCreateSymbol(ImplicitSegment == 3
                                                 ? "__ia16_stack_base"
                                                 : "__ia16_data_base"),
                OutContext));
        return MCConstantExpr::create(Bits, OutContext);
      }
      const GlobalValue *GV = nullptr;
      int64_t ByteOffset = 0;
      bool LogicalStage = false;
      if (protectedSymbol(HugeCV, GV, ByteOffset, LogicalStage)) {
        if (GV->getAddressSpace() >= 3)
          report_fatal_error("IA-16 protected huge static code/stack "
                             "conversion is unsupported");
        APInt Addend(32, ByteOffset);
        MCSymbol *Here = OutContext.createTempSymbol();
        OutStreamer->emitLabel(Here);
        const MCExpr *Target =
            MCSymbolRefExpr::create(getSymbol(GV), OutContext);
        if (CV->getType()->isIntegerTy() &&
            CV->getType()->getIntegerBitWidth() < 32) {
          unsigned Width = CV->getType()->getIntegerBitWidth();
          if (Width != 8 && Width != 16)
            report_fatal_error("IA-16 protected huge symbolic integer "
                               "initializer requires 8, 16, 32 or 64 bits");
          // Only the observed low bits survive. Keeping the addend in the
          // field also handles symbols defined in another translation unit.
          OutStreamer->emitRelocDirective(
              *MCSymbolRefExpr::create(Here, OutContext),
              Width == 8 ? "R_386_PLOW8" : "R_386_PLOW16", Target);
          return MCConstantExpr::create(Addend.trunc(Width).getZExtValue(),
                                        OutContext);
        }
        OutStreamer->emitRelocDirective(
            *MCSymbolRefExpr::create(Here, OutContext),
            AS == 1 ? "R_386_PFAR32" : "R_386_PHUGE32", Target);
        // Zero upper bits also preserve ptrtoint to an integer wider than 32.
        return MCConstantExpr::create(Addend.zextOrTrunc(32).getZExtValue(),
                                      OutContext);
      }
    }
    if (EmittingGlobalInitializer && TM.getCodeModel() != CodeModel::Tiny &&
        CV->getType()->isPointerTy()) {
      unsigned AS = CV->getType()->getPointerAddressSpace();
      if (AS == 1 || AS == 2 || AS == 4 || AS == 5) {
        GlobalValue *GV = nullptr;
        APInt Addend(AS == 4 ? 16 : 32, 0);
        if (IsConstantOffsetFromGlobal(const_cast<Constant *>(CV), GV, Addend,
                                       getDataLayout())) {
          // emitGlobalConstant calls us at the initializer's current byte.
          MCSymbol *Here = OutContext.createTempSymbol();
          OutStreamer->emitLabel(Here);
          const MCExpr *At = MCSymbolRefExpr::create(Here, OutContext);
          const MCExpr *Target =
              MCSymbolRefExpr::create(getSymbol(GV), OutContext);
          if (ProtectedMode && AS == 4) {
            OutStreamer->emitRelocDirective(*At, "R_386_PCODE16", Target);
            return MCConstantExpr::create(Addend.getZExtValue(), OutContext);
          }
          if (LinearHuge && (AS == 1 || AS == 2)) {
            OutStreamer->emitRelocDirective(
                *At, AS == 1 ? "R_386_PFAR32" : "R_386_PHUGE32", Target);
            return MCConstantExpr::create(Addend.getSExtValue(), OutContext);
          }
          if (ProtectedMode && (AS == 1 || AS == 5)) {
            OutStreamer->emitRelocDirective(*At, "R_386_OFF16", Target);
            const MCExpr *SelectorAt = MCBinaryExpr::createAdd(
                At, MCConstantExpr::create(2, OutContext), OutContext);
            OutStreamer->emitRelocDirective(*SelectorAt, "R_386_SEL16", Target);
            // ELF32 uses REL relocations. Keep the object-relative addend in
            // the offset word and keep the selector word zero: offset
            // arithmetic must never carry into or modify a selector.
            return MCConstantExpr::create(Addend.getZExtValue() & 0xffff,
                                          OutContext);
          }
          if (AS == 1 || AS == 2) {
            // One four-byte REL field retains the full signed byte addend.
            // FAR32 keeps the object's segment; HUGE32 normalizes S+A.
            // Both require an MZ loader fixup in the resulting segment word.
            OutStreamer->emitRelocDirective(
                *At, AS == 1 ? "R_386_FAR32" : "R_386_HUGE32", Target);
            return MCConstantExpr::create(Addend.getSExtValue(), OutContext);
          }
          if (AS == 5) {
            // The two fields can be emitted separately by address
            // materialization. Both name the target, so their code segment
            // does not depend on adjacency or a caller-visible section name.
            OutStreamer->emitRelocDirective(*At, "R_386_CODEOFF16", Target);
            const MCExpr *SegmentAt = MCBinaryExpr::createAdd(
                At, MCConstantExpr::create(2, OutContext), OutContext);
            OutStreamer->emitRelocDirective(*SegmentAt, "R_386_CODESEG16",
                                            Target);
            return MCConstantExpr::create(Addend.getSExtValue(), OutContext);
          }
          if (!Addend.isZero())
            Target = MCBinaryExpr::createAdd(
                Target,
                MCConstantExpr::create(Addend.getSExtValue(), OutContext),
                OutContext);
          const MCExpr *Base = MCSymbolRefExpr::create(
              OutContext.getOrCreateSymbol("__ia16_code_base"), OutContext);
          OutStreamer->emitRelocDirective(*At, "R_386_16", Target);
          OutStreamer->emitRelocDirective(*At, "R_386_SUB16", Base);
          if (AS == 5) {
            const MCExpr *SegmentAt = MCBinaryExpr::createAdd(
                At, MCConstantExpr::create(2, OutContext), OutContext);
            OutStreamer->emitRelocDirective(*SegmentAt, "R_386_SEG16", Base);
          }
          return MCConstantExpr::create(Addend.getSExtValue(), OutContext);
        }
      }
    }
    return AsmPrinter::lowerConstant(CV, BaseCV, Offset);
  }

  void emitStartOfAsmFile(Module &M) override {
    StringRef RuntimeIdentity;
    if (StringRef Error = validateIA16RuntimeIdentity(M, RuntimeIdentity);
        !Error.empty())
      report_fatal_error(Error);
    LinearHuge = M.getTargetABIFromMD() == "huge-pm";
    MCSection *current = OutStreamer->getCurrentSectionOnly();
    MCSection *note = OutContext.getELFSection(".note.ia16.abi", ELF::SHT_NOTE,
                                               /*Flags=*/0);
    OutStreamer->switchSection(note);

    // Record the versioned IA-16 ABI implemented by this object. Keep the
    // owner, type, and descriptor stable: LLD uses them to reject links
    // between objects with incompatible IA-16 ABI revisions.
    emitAlignment(Align(4));
    OutStreamer->emitInt32(5);  // size of "IA16\0"
    OutStreamer->emitInt32(13); // size of "IA16-ABI:0.5\0"
    OutStreamer->emitInt32(1);  // IA-16 ABI version note
    OutStreamer->emitBytes(StringRef("IA16", 5));
    emitAlignment(Align(4));
    OutStreamer->emitBytes(
        StringRef(LinearHuge ? "IA16-ABI:0.6" : "IA16-ABI:0.5", 13));
    emitAlignment(Align(4));

    // Mode is a separate, additive note so objects remain ABI v0.5 and tools
    // that do not know the note can safely ignore it. Updated linkers use the
    // explicit mode to prevent real-mode SEGELF calculations in protected
    // output; an object without this note does not establish a mode.
    const auto *ProtectedMode = mdconst::extract_or_null<ConstantInt>(
        M.getModuleFlag("ia16-protected-mode"));
    this->ProtectedMode = ProtectedMode && !ProtectedMode->isZero();
    if (ProtectedMode) {
      MCSection *mode = OutContext.getELFSection(".note.ia16.mode",
                                                 ELF::SHT_NOTE, /*Flags=*/0);
      OutStreamer->switchSection(mode);
      emitAlignment(Align(4));
      OutStreamer->emitInt32(5); // size of "IA16\0"
      if (ProtectedMode->isZero()) {
        OutStreamer->emitInt32(15); // size of "IA16-MODE:real\0"
        OutStreamer->emitInt32(2);  // IA-16 mode note
        OutStreamer->emitBytes(StringRef("IA16", 5));
        emitAlignment(Align(4));
        OutStreamer->emitBytes(StringRef("IA16-MODE:real", 15));
      } else {
        OutStreamer->emitInt32(20); // size of "IA16-MODE:protected\0"
        OutStreamer->emitInt32(2);  // IA-16 mode note
        OutStreamer->emitBytes(StringRef("IA16", 5));
        emitAlignment(Align(4));
        OutStreamer->emitBytes(StringRef("IA16-MODE:protected", 20));
      }
      emitAlignment(Align(4));
    }

    if (!RuntimeIdentity.empty()) {
      OutStreamer->switchSection(OutContext.getELFSection(
          ".note.ia16.runtime", ELF::SHT_NOTE, /*Flags=*/0));
      emitAlignment(Align(4));
      OutStreamer->emitInt32(5);
      OutStreamer->emitInt32(RuntimeIdentity.size() + 1);
      OutStreamer->emitInt32(3);
      OutStreamer->emitBytes(StringRef("IA16", 5));
      emitAlignment(Align(4));
      OutStreamer->emitBytes(RuntimeIdentity);
      OutStreamer->emitInt8(0);
      emitAlignment(Align(4));
    }

    for (const GlobalAlias &Alias : M.aliases())
      if (Alias.getAddressSpace() == 2)
        emitHugeObjectNote(&Alias);

    if (LinearHuge) {
      if (!ProtectedMode)
        report_fatal_error("IA-16 huge-pm ABI requires protected mode");
      OutStreamer->switchSection(
          OutContext.getELFSection(".ia16.phuge", ELF::SHT_PROGBITS,
                                   ELF::SHF_ALLOC | ELF::SHF_GNU_RETAIN));
      emitAlignment(Align(4));
      MCSymbol *Here = OutContext.createTempSymbol();
      OutStreamer->emitLabel(Here);
      OutStreamer->emitRelocDirective(
          *MCSymbolRefExpr::create(Here, OutContext), "R_386_PHUGE_ABI",
          MCConstantExpr::create(0, OutContext));
      OutStreamer->emitInt32(0);
    }
    OutStreamer->switchSection(current);
  }

  bool PrintAsmOperand(const MachineInstr *MI, unsigned OpNo,
                       const char *ExtraCode, raw_ostream &OS) override {
    if (ExtraCode && *ExtraCode)
      return AsmPrinter::PrintAsmOperand(MI, OpNo, ExtraCode, OS);
    const MachineOperand &MO = MI->getOperand(OpNo);
    if (MO.isReg()) {
      OS << '%'
         << StringRef(OutContext.getRegisterInfo()->getName(MO.getReg()))
                .lower();
      return false;
    }
    if (MO.isImm()) {
      OS << '$' << MO.getImm();
      return false;
    }
    if (MO.isGlobal() || MO.isSymbol()) {
      OS << '$';
      PrintSymbolOperand(MO, OS);
      return false;
    }
    return true;
  }

  void emitInstruction(const MachineInstr *MI) override {
    if (ProtectedMode && MI->getOpcode() == X86::IA16_CALL16r) {
      MCSymbol *Here = OutContext.createTempSymbol();
      OutStreamer->emitLabel(Here);
      OutStreamer->emitRelocDirective(
          *MCSymbolRefExpr::create(Here, OutContext), "R_386_PCALL16",
          MCConstantExpr::create(0, OutContext));
    }
    MCInst Inst;
    Inst.setOpcode(MI->getOpcode());
    if (MI->getOpcode() == X86::IA16_TCRETURN)
      Inst.setOpcode(X86::JMP_2);
    if (MI->getOpcode() == X86::RET16 || MI->getOpcode() == X86::LRET16 ||
        MI->getOpcode() == X86::RETI16 || MI->getOpcode() == X86::LRETI16) {
      if (MI->getOpcode() == X86::RETI16 || MI->getOpcode() == X86::LRETI16)
        Inst.addOperand(MCOperand::createImm(MI->getOperand(0).getImm()));
      EmitToStreamer(*OutStreamer, Inst);
      return;
    }
    if (MI->getOpcode() == X86::IA16_DATA_SELECTOR) {
      assert(ProtectedMode &&
             "data-selector materialization requires protected mode");
      MCInst Move;
      Move.setOpcode(X86::MOV16ri);
      Move.addOperand(MCOperand::createReg(MI->getOperand(0).getReg()));
      Move.addOperand(MCOperand::createImm(0));
      MCSymbol *Start = OutContext.createTempSymbol();
      OutStreamer->emitLabel(Start);
      const MCExpr *At = MCBinaryExpr::createAdd(
          MCSymbolRefExpr::create(Start, OutContext),
          MCConstantExpr::create(1, OutContext), OutContext);
      const MCExpr *DataBase = MCSymbolRefExpr::create(
          OutContext.getOrCreateSymbol("__ia16_data_base"), OutContext);
      OutStreamer->emitRelocDirective(*At, "R_386_SEL16", DataBase);
      EmitToStreamer(*OutStreamer, Move);
      return;
    }
    if (MI->getOpcode() == X86::IA16_CODE_OFFSET ||
        MI->getOpcode() == X86::IA16_FAR_CODE_OFFSET ||
        MI->getOpcode() == X86::IA16_CODE_SEGMENT ||
        MI->getOpcode() == X86::IA16_DATA_OFFSET ||
        MI->getOpcode() == X86::IA16_DATA_SEGMENT) {
      bool Data = MI->getOpcode() == X86::IA16_DATA_OFFSET ||
                  MI->getOpcode() == X86::IA16_DATA_SEGMENT;
      // MOV r16, imm16: place relocations at the immediate, not the opcode.
      MCInst Move;
      Move.setOpcode(X86::MOV16ri);
      Move.addOperand(MCOperand::createReg(MI->getOperand(0).getReg()));
      int64_t Addend = 0;
      const MCExpr *Target = nullptr;
      if (MI->getOpcode() == X86::IA16_CODE_OFFSET ||
          MI->getOpcode() == X86::IA16_FAR_CODE_OFFSET ||
          MI->getOpcode() == X86::IA16_CODE_SEGMENT ||
          MI->getOpcode() == X86::IA16_DATA_OFFSET ||
          MI->getOpcode() == X86::IA16_DATA_SEGMENT) {
        const MachineOperand &MO = MI->getOperand(1);
        Target = MCSymbolRefExpr::create(getSymbol(MO.getGlobal()), OutContext);
        Addend = MO.getOffset();
        // ELF32 uses REL relocations, so the addend must remain in the
        // relocated immediate.  Putting it only in the .reloc target
        // expression loses nonzero field/array offsets when MC writes the
        // object, causing distinct far fields to alias at offset zero.
      }
      const bool Segment = MI->getOpcode() == X86::IA16_CODE_SEGMENT ||
                           MI->getOpcode() == X86::IA16_DATA_SEGMENT;
      Move.addOperand(MCOperand::createImm(Segment ? 0 : Addend));
      MCSymbol *Start = OutContext.createTempSymbol();
      OutStreamer->emitLabel(Start);
      const MCExpr *At = MCBinaryExpr::createAdd(
          MCSymbolRefExpr::create(Start, OutContext),
          MCConstantExpr::create(1, OutContext), OutContext);
      const MCExpr *Base = MCSymbolRefExpr::create(
          OutContext.getOrCreateSymbol(Data ? "__ia16_data_base"
                                            : "__ia16_code_base"),
          OutContext);
      if (ProtectedMode && MI->getOpcode() == X86::IA16_CODE_OFFSET) {
        OutStreamer->emitRelocDirective(*At, "R_386_PCODE16", Target);
      } else if (ProtectedMode &&
                 (MI->getOpcode() == X86::IA16_FAR_CODE_OFFSET ||
                  MI->getOpcode() == X86::IA16_DATA_OFFSET)) {
        OutStreamer->emitRelocDirective(*At, "R_386_OFF16", Target);
      } else if (ProtectedMode && (MI->getOpcode() == X86::IA16_CODE_SEGMENT ||
                                   MI->getOpcode() == X86::IA16_DATA_SEGMENT)) {
        StringRef Reloc = "R_386_SEL16";
        if (LinearHuge && Data)
          Reloc = MI->getOperand(1).getGlobal()->getAddressSpace() == 2
                      ? "R_386_PLINEARHI16"
                      : "R_386_PDATASEL16";
        OutStreamer->emitRelocDirective(*At, Reloc, Target);
      } else if (MI->getOpcode() == X86::IA16_DATA_OFFSET &&
                 TM.getCodeModel() != CodeModel::Tiny) {
        OutStreamer->emitRelocDirective(*At, "R_386_HUGE8", Target);
      } else if (MI->getOpcode() == X86::IA16_DATA_SEGMENT) {
        OutStreamer->emitRelocDirective(*At, "R_386_SEG16", Target);
      } else if (MI->getOpcode() == X86::IA16_CODE_SEGMENT) {
        OutStreamer->emitRelocDirective(*At, "R_386_CODESEG16", Target);
      } else if (MI->getOpcode() == X86::IA16_FAR_CODE_OFFSET &&
                 TM.getCodeModel() != CodeModel::Tiny) {
        OutStreamer->emitRelocDirective(*At, "R_386_CODEOFF16", Target);
      } else if (Target) {
        OutStreamer->emitRelocDirective(*At, "R_386_16", Target);
        // Tiny offsets are PSP-relative and both segment bases are zero.
        if (TM.getCodeModel() != CodeModel::Tiny)
          OutStreamer->emitRelocDirective(*At, "R_386_SUB16", Base);
      } else
        llvm_unreachable("IA-16 address materialization requires a target");
      EmitToStreamer(*OutStreamer, Move);
      return;
    }
    if (MI->getOpcode() == X86::IA16_FARCALL ||
        MI->getOpcode() == X86::IA16_FARCALLtiny) {
      const MachineOperand &Target = MI->getOperand(0);
      const MCExpr *CalleeSymbol = MCSymbolRefExpr::create(
          Target.isGlobal()
              ? getSymbol(Target.getGlobal())
              : OutContext.getOrCreateSymbol(Target.getSymbolName()),
          OutContext);
      const MCExpr *Callee = CalleeSymbol;
      if (Target.isGlobal() && Target.getOffset())
        Callee = MCBinaryExpr::createAdd(
            Callee, MCConstantExpr::create(Target.getOffset(), OutContext),
            OutContext);
      if (MI->getOpcode() == X86::IA16_FARCALLtiny) {
        MCInst Push;
        Push.setOpcode(X86::PUSHCS16);
        EmitToStreamer(*OutStreamer, Push);
        MCInst Call;
        Call.setOpcode(X86::IA16_CALLpcrel16);
        Call.addOperand(MCOperand::createExpr(Callee));
        EmitToStreamer(*OutStreamer, Call);
      } else {
        // Real-mode far calls use a paragraph base. Protected-mode calls keep
        // the selector in the symbol value's upper word and the descriptor
        // offset in its lower word; the linker validates both relocations.
        OutStreamer->emitInt8(0x9a);
        MCSymbol *Offset = OutContext.createTempSymbol();
        OutStreamer->emitLabel(Offset);
        const MCExpr *At = MCSymbolRefExpr::create(Offset, OutContext);
        OutStreamer->emitRelocDirective(
            *At, ProtectedMode ? "R_386_OFF16" : "R_386_16",
            ProtectedMode ? CalleeSymbol : Callee);
        if (!ProtectedMode) {
          const MCExpr *Base = MCSymbolRefExpr::create(
              OutContext.getOrCreateSymbol("__ia16_code_base"), OutContext);
          OutStreamer->emitRelocDirective(*At, "R_386_SUB16", Base);
        }
        OutStreamer->emitInt16(
            ProtectedMode && Target.isGlobal() ? Target.getOffset() : 0);
        MCSymbol *Segment = OutContext.createTempSymbol();
        OutStreamer->emitLabel(Segment);
        const MCExpr *SegmentAt = MCSymbolRefExpr::create(Segment, OutContext);
        if (ProtectedMode)
          OutStreamer->emitRelocDirective(*SegmentAt, "R_386_SEL16",
                                          CalleeSymbol);
        else {
          const MCExpr *Base = MCSymbolRefExpr::create(
              OutContext.getOrCreateSymbol("__ia16_code_base"), OutContext);
          OutStreamer->emitRelocDirective(*SegmentAt, "R_386_SEG16", Base);
        }
        OutStreamer->emitInt16(0);
      }
      return;
    }
    unsigned OperandIndex = 0;
    for (const MachineOperand &MO : MI->operands()) {
      if (MI->isCall() && OperandIndex++ >= MI->getDesc().getNumOperands())
        break;
      if (MO.isRegMask() || (MO.isReg() && MO.isImplicit()))
        continue;
      if (MO.isReg()) {
        Inst.addOperand(MCOperand::createReg(MO.getReg()));
        continue;
      }
      if (MO.isImm()) {
        Inst.addOperand(MCOperand::createImm(MO.getImm()));
        continue;
      }
      if (MO.isGlobal()) {
        const MCExpr *Expr =
            MCSymbolRefExpr::create(getSymbol(MO.getGlobal()), OutContext);
        if (MO.getOffset())
          Expr = MCBinaryExpr::createAdd(
              Expr, MCConstantExpr::create(MO.getOffset(), OutContext),
              OutContext);
        Inst.addOperand(MCOperand::createExpr(Expr));
        continue;
      }
      if (MO.isSymbol()) {
        const MCExpr *Expr = MCSymbolRefExpr::create(
            OutContext.getOrCreateSymbol(MO.getSymbolName()), OutContext);
        Inst.addOperand(MCOperand::createExpr(Expr));
        continue;
      }
      if (MO.isMBB()) {
        const MCExpr *Expr =
            MCSymbolRefExpr::create(MO.getMBB()->getSymbol(), OutContext);
        Inst.addOperand(MCOperand::createExpr(Expr));
        continue;
      }
      report_fatal_error("unsupported IA-16 assembly operand");
    }
    EmitToStreamer(*OutStreamer, Inst);
  }

  static char ID;
};
} // end anonymous namespace

char IA16AsmPrinter::ID = 0;

extern "C" LLVM_C_ABI void LLVMInitializeIA16AsmPrinter() {
  static RegisterAsmPrinter<IA16AsmPrinter> IA16(getTheIA16Target());
}
