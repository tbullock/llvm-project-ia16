//===-- IA16FrameLowering.cpp - IA-16 frame lowering ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16FrameLowering.h"
#include "IA16MachineFunctionInfo.h"
#include "IA16Subtarget.h"
#include "llvm/CodeGen/MachineBasicBlock.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/MC/MCDwarf.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Target/TargetMachine.h"

using namespace llvm;

namespace {
// This describes ordinary return records, not interrupt or general unwind
// support. In particular, an SP-based nonleaf needs per-push CFA accounting.
bool hasOrdinaryFrameCFI(const MachineFunction &MF, bool HasFP) {
  const auto &MFI = MF.getFrameInfo();
  const auto *TRI = MF.getSubtarget<IA16Subtarget>().getRegisterInfo();
  if (!HasFP)
    for (const MachineBasicBlock &Block : MF)
      for (const MachineInstr &MI : Block)
        if (!MI.isReturn() &&
            (MI.isInlineAsm() || MI.modifiesRegister(X86::SP, TRI)))
          return false;
  return !MF.getFunction().hasFnAttribute("ia16-interrupt") &&
         MFI.getMaxAlign() <= Align(2) && !MFI.hasVarSizedObjects() &&
         !MFI.hasTailCall() &&
         (HasFP || (!MFI.hasCalls() && !MFI.getStackSize()));
}

void emitFrameCFI(MachineFunction &MF, MachineBasicBlock &MBB,
                  MachineBasicBlock::iterator I, const DebugLoc &DL,
                  const MCCFIInstruction &CFI) {
  const auto &TII = *MF.getSubtarget<IA16Subtarget>().getInstrInfo();
  BuildMI(MBB, I, DL, TII.get(TargetOpcode::CFI_INSTRUCTION))
      .addCFIIndex(MF.addFrameInst(CFI));
}
} // namespace

bool IA16FrameLowering::hasFPImpl(const MachineFunction &MF) const {
  return MF.getFunction().hasFnAttribute("ia16-interrupt") ||
         MF.disableFramePointerElim() ||
         MF.getFrameInfo().getMaxAlign() > Align(2) ||
         MF.getFrameInfo().hasStackObjects() ||
         MF.getFrameInfo().hasVarSizedObjects() ||
         MF.getFrameInfo().isFrameAddressTaken();
}

StackOffset
IA16FrameLowering::getFrameIndexReference(const MachineFunction &MF, int FI,
                                          Register &FrameReg) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  const bool AlignedLocal = FI >= 0 && MFI.getMaxAlign() > Align(2);
  const bool HasFP = hasFP(MF);
  // Use exactly the bases and displacements used by frame-index elimination.
  // In particular, a BP-relative local does not include the total frame size.
  FrameReg = AlignedLocal ? X86::SI : HasFP ? X86::BP : X86::SP;
  int64_t Offset = MFI.getObjectOffset(FI);
  if (HasFP) {
    if (FI < 0)
      Offset += 2;
  } else {
    Offset += MFI.getStackSize();
  }
  return StackOffset::getFixed(Offset);
}

void IA16FrameLowering::emitPrologue(MachineFunction &MF,
                                     MachineBasicBlock &MBB) const {
  const auto &STI = MF.getSubtarget<IA16Subtarget>();
  const auto &TII = *STI.getInstrInfo();
  MachineBasicBlock::iterator I = MBB.begin();
  DebugLoc DL = I == MBB.end() ? DebugLoc() : I->getDebugLoc();
  const bool ProtectedInterrupt =
      STI.isProtectedMode() &&
      MF.getFunction().hasFnAttribute("ia16-interrupt");
  const Align LocalAlign = MF.getFrameInfo().getMaxAlign();
  const bool Realign = LocalAlign > Align(2);
  const bool FrameMoves = MF.needsFrameMoves();
  const bool OrdinaryCFI = hasOrdinaryFrameCFI(MF, hasFP(MF));
  const auto &TRI = *STI.getRegisterInfo();
  const unsigned DwarfSP = TRI.getDwarfRegNum(X86::SP, true);
  const unsigned DwarfBP = TRI.getDwarfRegNum(X86::BP, true);
  const unsigned DwarfIP = TRI.getDwarfRegNum(X86::IP, true);
  const unsigned DwarfCS = TRI.getDwarfRegNum(X86::CS, true);
  const int32_t ReturnBytes = MF.getFunction().getAddressSpace() == 5 ? 4 : 2;
  auto CFI = [&](const MCCFIInstruction &Inst) {
    if (FrameMoves)
      emitFrameCFI(MF, MBB, I, DL, Inst);
  };
  if (!OrdinaryCFI) {
    // Do not leave the near CIE's plausible but incorrect return rule active.
    CFI(MCCFIInstruction::createUndefined(nullptr, DwarfIP));
  } else {
    CFI(MCCFIInstruction::cfiDefCfa(nullptr, DwarfSP, ReturnBytes));
    CFI(MCCFIInstruction::createOffset(nullptr, DwarfIP, -ReturnBytes));
    CFI(MCCFIInstruction::createSameValue(nullptr, DwarfBP));
    if (ReturnBytes == 4)
      CFI(MCCFIInstruction::createOffset(nullptr, DwarfCS, -2));
    else
      CFI(MCCFIInstruction::createSameValue(nullptr, DwarfCS));
  }
  if (Realign) {
    // A fixed inline-assembly operand can name a reserved register. Reject
    // both uses (whose input copy would overwrite SI) and clobbers/outputs.
    const auto *TRI = STI.getRegisterInfo();
    for (const MachineBasicBlock &Block : MF)
      for (const MachineInstr &MI : Block)
        if (MI.isInlineAsm() && (MI.readsRegister(X86::SI, TRI) ||
                                 MI.modifiesRegister(X86::SI, TRI)))
          MF.getFunction().getContext().emitError(
              "IA-16 inline assembly cannot use SI in a stack-realigned "
              "function");
  }
  // PEI's StackSize includes locals, temporaries and callee-save spill slots,
  // but not the explicit pushes below or transient outgoing arguments.
  // This proves segment representability, not available runtime stack space.
  uint64_t Extent = 0;
  auto Include = [&](uint64_t Bytes) {
    if (Bytes > 65535 - Extent)
      report_fatal_error("IA-16 static stack extent exceeds 65535 bytes");
    Extent += Bytes;
  };
  const auto *Info = MF.getInfo<IA16MachineFunctionInfo>();
  Include(MF.getFrameInfo().getStackSize());
  Include(Info->getIncomingStackBytes());
  Include(MF.getFunction().hasFnAttribute("ia16-interrupt")
              ? 6
              : (MF.getFunction().getAddressSpace() == 5 ? 4 : 2));
  Include(hasFP(MF) ? 2 : 0);
  // The incoming stack is word aligned. Account for the saved local-base
  // register and every possible byte discarded by the alignment mask.
  if (Realign)
    Include(2 + LocalAlign.value() - 2);
  Include(ProtectedInterrupt ? 4 : 0);
  Include(Info->getMaxOutgoingStackExtent());
  // Far-access expansion temporarily saves ES outside the PEI spill area.
  // Conservatively allow this even when its liveness does not overlap a call.
  bool HasFarAccess = false;
  for (const MachineBasicBlock &Block : MF)
    for (const MachineInstr &MI : Block)
      HasFarAccess |= MI.getOpcode() == X86::IA16_FARLOAD8 ||
                      MI.getOpcode() == X86::IA16_FARLOAD16 ||
                      MI.getOpcode() == X86::IA16_FARSTORE8 ||
                      MI.getOpcode() == X86::IA16_FARSTORE16;
  Include(HasFarAccess ? 2 : 0);
  if (ProtectedInterrupt) {
    // An interrupt gate preserves arbitrary incoming DS. Save AX and DS before
    // establishing the C near-data invariant; epilogue restores both.
    MBB.addLiveIn(X86::AX);
    MBB.addLiveIn(X86::DS);
    BuildMI(MBB, I, DL, TII.get(X86::IA16_PUSH16r)).addReg(X86::AX);
    BuildMI(MBB, I, DL, TII.get(X86::PUSHDS16))
        .addReg(X86::DS, RegState::Implicit)
        .addReg(X86::SP, RegState::Implicit)
        .addReg(X86::SP, RegState::ImplicitDefine);
  }
  if (hasFP(MF)) {
    BuildMI(MBB, I, DL, TII.get(X86::IA16_PUSH16r)).addReg(X86::BP);
    if (OrdinaryCFI) {
      CFI(MCCFIInstruction::cfiDefCfaOffset(nullptr, ReturnBytes + 2));
      CFI(MCCFIInstruction::createOffset(nullptr, DwarfBP, -ReturnBytes - 2));
    }
    BuildMI(MBB, I, DL, TII.get(X86::MOV16rr), X86::BP).addReg(X86::SP);
    if (OrdinaryCFI)
      CFI(MCCFIInstruction::createDefCfaRegister(nullptr, DwarfBP));
  }
  if (Realign) {
    MBB.addLiveIn(X86::SI);
    BuildMI(MBB, I, DL, TII.get(X86::IA16_PUSH16r)).addReg(X86::SI);
    BuildMI(MBB, I, DL, TII.get(X86::AND16ri), X86::SP)
        .addReg(X86::SP)
        .addImm(-int64_t(LocalAlign.value()));
    BuildMI(MBB, I, DL, TII.get(X86::MOV16rr), X86::SI).addReg(X86::SP);
  }
  uint64_t StackSize = MF.getFrameInfo().getStackSize();
  if (StackSize)
    BuildMI(MBB, I, DL, TII.get(X86::SUB16ri), X86::SP)
        .addReg(X86::SP)
        .addImm(StackSize);
  // The interrupted code may have set DF. Give C callees the usual forward
  // direction; IRET restores the original FLAGS from the hardware frame.
  if (MF.getFunction().hasFnAttribute("ia16-interrupt"))
    BuildMI(MBB, I, DL, TII.get(X86::CLD));
  if (ProtectedInterrupt) {
    BuildMI(MBB, I, DL, TII.get(X86::IA16_DATA_SELECTOR), X86::AX);
    BuildMI(MBB, I, DL, TII.get(X86::MOV16sr), X86::DS).addReg(X86::AX);
  }
}

void IA16FrameLowering::emitEpilogue(MachineFunction &MF,
                                     MachineBasicBlock &MBB) const {
  const auto &STI = MF.getSubtarget<IA16Subtarget>();
  const auto &TII = *STI.getInstrInfo();
  MachineBasicBlock::iterator I = MBB.getFirstTerminator();
  DebugLoc DL = I == MBB.end() ? DebugLoc() : I->getDebugLoc();
  uint64_t StackSize = MF.getFrameInfo().getStackSize();
  const bool FrameMoves =
      MF.needsFrameMoves() && hasOrdinaryFrameCFI(MF, hasFP(MF));
  const auto &TRI = *STI.getRegisterInfo();
  const unsigned DwarfSP = TRI.getDwarfRegNum(X86::SP, true);
  const unsigned DwarfBP = TRI.getDwarfRegNum(X86::BP, true);
  const int32_t ReturnBytes = MF.getFunction().getAddressSpace() == 5 ? 4 : 2;
  auto CFI = [&](const MCCFIInstruction &Inst) {
    if (FrameMoves)
      emitFrameCFI(MF, MBB, I, DL, Inst);
  };
  auto NextBlock = std::next(MBB.getIterator());
  const bool RestoreBodyState = NextBlock != MF.end();
  if (FrameMoves && hasFP(MF) && RestoreBodyState)
    CFI(MCCFIInstruction::createRememberState(nullptr));
  if (hasFP(MF)) {
    if (MF.getFrameInfo().getMaxAlign() > Align(2))
      BuildMI(MBB, I, DL, TII.get(X86::MOV16rm), X86::SI)
          .addReg(X86::BP)
          .addImm(1)
          .addReg(0)
          .addImm(-2)
          .addReg(X86::SS);
    if (StackSize || MF.getFrameInfo().getMaxAlign() > Align(2))
      BuildMI(MBB, I, DL, TII.get(X86::MOV16rr), X86::SP).addReg(X86::BP);
    if (FrameMoves)
      CFI(MCCFIInstruction::cfiDefCfa(nullptr, DwarfSP, ReturnBytes + 2));
    BuildMI(MBB, I, DL, TII.get(X86::IA16_POP16r), X86::BP);
    if (FrameMoves) {
      CFI(MCCFIInstruction::cfiDefCfaOffset(nullptr, ReturnBytes));
      CFI(MCCFIInstruction::createSameValue(nullptr, DwarfBP));
      // A CFI instruction cannot follow a terminator in a machine block.
      // Reset linear assembly state at the next layout block instead.
      if (RestoreBodyState)
        emitFrameCFI(MF, *NextBlock, NextBlock->begin(), DL,
                     MCCFIInstruction::createRestoreState(nullptr));
    }
  } else if (StackSize) {
    BuildMI(MBB, I, DL, TII.get(X86::ADD16ri), X86::SP)
        .addReg(X86::SP)
        .addImm(StackSize);
  }
  if (STI.isProtectedMode() &&
      MF.getFunction().hasFnAttribute("ia16-interrupt")) {
    BuildMI(MBB, I, DL, TII.get(X86::POPDS16))
        .addReg(X86::SP, RegState::Implicit)
        .addReg(X86::SP, RegState::ImplicitDefine)
        .addReg(X86::DS, RegState::ImplicitDefine);
    BuildMI(MBB, I, DL, TII.get(X86::IA16_POP16r), X86::AX);
  }
}

MachineBasicBlock::iterator IA16FrameLowering::eliminateCallFramePseudoInstr(
    MachineFunction &MF, MachineBasicBlock &MBB,
    MachineBasicBlock::iterator I) const {
  int64_t Bytes = I->getOperand(0).getImm();
  if (Bytes < 0 || Bytes > 65535 || (Bytes & 1))
    report_fatal_error(
        "IA-16 call stack adjustment exceeds word-aligned 16-bit range");
  if (I->getOpcode() == X86::IA16_ADJCALLSTACKUP) {
    int64_t Popped = I->getOperand(1).getImm();
    if (Popped < 0 || Popped > Bytes || (Popped & 1))
      report_fatal_error(
          "IA-16 call stack adjustment exceeds word-aligned 16-bit range");
    int64_t Amount = Bytes - Popped;
    if (Amount) {
      const auto &TII = *MF.getSubtarget<IA16Subtarget>().getInstrInfo();
      BuildMI(MBB, I, I->getDebugLoc(), TII.get(X86::ADD16ri), X86::SP)
          .addReg(X86::SP)
          .addImm(Amount);
    }
  }
  return MBB.erase(I);
}
