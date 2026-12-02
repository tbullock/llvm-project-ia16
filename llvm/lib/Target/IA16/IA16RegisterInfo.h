//===-- IA16RegisterInfo.h - IA-16 register information --------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_IA16_IA16REGISTERINFO_H
#define LLVM_LIB_TARGET_IA16_IA16REGISTERINFO_H

#include "MCTargetDesc/X86MCTargetDesc.h"
#include "X86RegisterInfo.h"

namespace llvm {

class IA16RegisterInfo final : public X86GenRegisterInfo {
public:
  IA16RegisterInfo();

  ArrayRef<MCPhysReg> getRawAllocationOrder(const TargetRegisterClass &RC,
                                            const MachineFunction &,
                                            bool = false) const override {
    // Shared X86 classes can be queried when computing register pressure, but
    // their generated alternate orders assume an X86Subtarget. IA-16 uses the
    // declared order and filters unavailable registers through getReservedRegs.
    return RC.getRegisters();
  }

  const MCPhysReg *getCalleeSavedRegs(const MachineFunction *MF) const override;
  const uint32_t *getCallPreservedMask(const MachineFunction &MF,
                                       CallingConv::ID CC) const override;
  BitVector getReservedRegs(const MachineFunction &MF) const override;
  bool shouldCoalesce(MachineInstr *MI, const TargetRegisterClass *SrcRC,
                      unsigned SubReg, const TargetRegisterClass *DstRC,
                      unsigned DstSubReg, const TargetRegisterClass *NewRC,
                      LiveIntervals &LIS) const override;
  bool eliminateFrameIndex(MachineBasicBlock::iterator II, int SPAdj,
                           unsigned FIOperandNum,
                           RegScavenger *RS = nullptr) const override;
  Register getFrameRegister(const MachineFunction &MF) const override;
};

} // end namespace llvm

#endif // LLVM_LIB_TARGET_IA16_IA16REGISTERINFO_H
