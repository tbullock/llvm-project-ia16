//===-- IA16RegisterInfo.cpp - IA-16 register information ----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16RegisterInfo.h"
#include "IA16Subtarget.h"
#include "MCTargetDesc/X86MCTargetDesc.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/CodeGen/MachineOperand.h"
#include "llvm/Support/ErrorHandling.h"
#include <mutex>
#include <vector>

using namespace llvm;

IA16RegisterInfo::IA16RegisterInfo()
    : X86GenRegisterInfo(X86::IP, DWARFFlavour::IA16, DWARFFlavour::IA16,
                         X86::IP) {}

const MCPhysReg *
IA16RegisterInfo::getCalleeSavedRegs(const MachineFunction *MF) const {
  // An interrupt can arrive between arbitrary instructions. Preserve every
  // register modified by the handler, including call-clobbered registers used
  // by its callees. BP is saved by frame lowering; SP, SS and CS are not
  // allocatable and the hardware frame restores CS and FLAGS with IRET.
  static const MCPhysReg InterruptSaved[] = {X86::AX, X86::BX, X86::CX,
                                             X86::DX, X86::SI, X86::DI,
                                             X86::DS, X86::ES, 0};
  // Protected interrupt frame lowering saves AX and DS before installing the
  // near-data selector, so PEI must not allocate duplicate spill slots.
  static const MCPhysReg ProtectedInterruptSaved[] = {
      X86::BX, X86::CX, X86::DX, X86::SI, X86::DI, X86::ES, 0};
  if (MF && MF->getFunction().hasFnAttribute("ia16-interrupt") &&
      MF->getSubtarget<IA16Subtarget>().isProtectedMode())
    return ProtectedInterruptSaved;
  if (MF && MF->getFunction().hasFnAttribute("ia16-interrupt"))
    return InterruptSaved;

  // Match the gcc-ia16 cdecl baseline: SI, DI, BP, and ES are call-saved.
  // BP is handled explicitly by frame lowering.  ES remains reserved for
  // allocation, but listing it here makes explicit inline-assembly clobbers
  // acquire the required callee save and restore.
  static const MCPhysReg CalleeSaved[] = {X86::SI, X86::DI, X86::ES, 0};
  return CalleeSaved;
}

const uint32_t *IA16RegisterInfo::getCallPreservedMask(const MachineFunction &,
                                                       CallingConv::ID) const {
  static std::vector<uint32_t> Mask(
      MachineOperand::getRegMaskSize(X86::NUM_TARGET_REGS), 0);
  static std::once_flag Once;
  std::call_once(Once, [&] {
    for (MCPhysReg Reg :
         {X86::SI, X86::DI, X86::BP, X86::SP, X86::ES, X86::SS}) {
      for (MCRegAliasIterator I(Reg, this, true); I.isValid(); ++I)
        Mask[*I / 32] |= 1u << (*I % 32);
    }
  });
  return Mask.data();
}

BitVector IA16RegisterInfo::getReservedRegs(const MachineFunction &MF) const {
  BitVector Reserved(getNumRegs(), true);

  // Unreserve precisely the physical registers represented by the IA-16
  // allocation classes and their aliases.  SP remains reserved.
  for (MCPhysReg Reg : X86::IA16_GR16RegClass)
    Reserved.reset(Reg);
  for (MCPhysReg Reg : X86::IA16_GR8RegClass)
    Reserved.reset(Reg);

  // SP is not a legal 8086 addressing base. Reserve BP in every function so
  // spills discovered during register allocation can always acquire a frame
  // pointer without changing the allocation contract after the fact.
  Reserved.set(X86::SP);
  Reserved.set(X86::BP);
  // BP continues to address incoming arguments. SI is a stable, aligned base
  // for locals even when dynamic allocations change SP. Frame lowering saves
  // the incoming SI explicitly before establishing this base.
  if (MF.getFrameInfo().getMaxAlign() > Align(2))
    Reserved.set(X86::SI);

  return Reserved;
}

bool IA16RegisterInfo::shouldCoalesce(
    MachineInstr *MI, const TargetRegisterClass *SrcRC, unsigned,
    const TargetRegisterClass *DstRC, unsigned,
    const TargetRegisterClass *NewRC, LiveIntervals &) const {
  // A byte-capable value and an 8086 address base intersect only at BX.
  // Coalescing two broad live ranges into that singleton can make a later
  // two-input instruction impossible to allocate even after spilling.
  // Keep the copies so each constrained use retains its original class.
  if (NewRC != SrcRC || NewRC != DstRC) {
    BitVector Reserved = getReservedRegs(*MI->getMF());
    unsigned Available = 0;
    for (MCPhysReg Reg : *NewRC)
      Available += !Reserved.test(Reg);
    if (Available < 2)
      return false;
  }
  return true;
}

bool IA16RegisterInfo::eliminateFrameIndex(MachineBasicBlock::iterator II,
                                           int SPAdj, unsigned FIOperandNum,
                                           RegScavenger *) const {
  assert(SPAdj == 0 && "unexpected IA-16 stack adjustment");
  MachineInstr &MI = *II;
  MachineFunction &MF = *MI.getParent()->getParent();
  int FrameIndex = MI.getOperand(FIOperandNum).getIndex();
  bool HasFP = MF.getSubtarget<IA16Subtarget>().getFrameLowering()->hasFP(MF);
  int64_t Offset = MF.getFrameInfo().getObjectOffset(FrameIndex);
  const bool AlignedLocal =
      FrameIndex >= 0 && MF.getFrameInfo().getMaxAlign() > Align(2);
  if (HasFP) {
    if (FrameIndex < 0)
      Offset += 2; // Account for the BP pushed by the prologue.
  } else {
    Offset += MF.getFrameInfo().getStackSize();
  }
  Offset += MI.getOperand(FIOperandNum + 3).getImm();

  // X86 memory operands are base, scale, index, displacement, segment.
  MI.getOperand(FIOperandNum)
      .ChangeToRegister(AlignedLocal ? X86::SI
                        : HasFP      ? X86::BP
                                     : X86::SP,
                        false);
  MI.getOperand(FIOperandNum + 3).ChangeToImmediate(Offset);
  // Unlike BP, SI addresses DS by default. Stack objects retain SS even when
  // the caller's data segment differs. LEA only computes the offset.
  if (AlignedLocal && MI.getOpcode() != X86::LEA16r)
    MI.getOperand(FIOperandNum + 4).ChangeToRegister(X86::SS, false);
  return false;
}

Register IA16RegisterInfo::getFrameRegister(const MachineFunction &MF) const {
  return MF.getSubtarget<IA16Subtarget>().getFrameLowering()->hasFP(MF)
             ? X86::BP
             : X86::SP;
}
