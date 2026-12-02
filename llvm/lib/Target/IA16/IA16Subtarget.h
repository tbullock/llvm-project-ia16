//===-- IA16Subtarget.h - IA-16 subtarget information ---------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_IA16_IA16SUBTARGET_H
#define LLVM_LIB_TARGET_IA16_IA16SUBTARGET_H

#include "IA16FrameLowering.h"
#include "IA16ISelLowering.h"
#include "IA16InstrInfo.h"
#include "llvm/ADT/BitmaskEnum.h"
#include "llvm/CodeGen/SelectionDAGTargetInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/TargetParser/IA16TargetParser.h"

#define GET_SUBTARGETINFO_HEADER
#include "X86GenSubtargetInfo.inc"

namespace llvm {

class IA16SelectionDAGInfo final : public SelectionDAGTargetInfo {
public:
  SDValue EmitTargetCodeForMemcpy(SelectionDAG &DAG, const SDLoc &DL,
                                  SDValue Chain, SDValue Dst, SDValue Src,
                                  SDValue Size, Align DstAlign, Align SrcAlign,
                                  bool IsVolatile, bool AlwaysInline,
                                  bool &IsTailCall, MachinePointerInfo DstInfo,
                                  MachinePointerInfo SrcInfo) const override;
  SDValue EmitTargetCodeForMemmove(SelectionDAG &DAG, const SDLoc &DL,
                                   SDValue Chain, SDValue Dst, SDValue Src,
                                   SDValue Size, Align DstAlign, Align SrcAlign,
                                   bool IsVolatile, bool &IsTailCall,
                                   MachinePointerInfo DstInfo,
                                   MachinePointerInfo SrcInfo) const override;
  SDValue EmitTargetCodeForMemset(SelectionDAG &DAG, const SDLoc &DL,
                                  SDValue Chain, SDValue Dst, SDValue Src,
                                  SDValue Size, Align Alignment,
                                  bool IsVolatile, bool AlwaysInline,
                                  bool &IsTailCall,
                                  MachinePointerInfo DstInfo) const override;
};

class IA16Subtarget final : public X86GenSubtargetInfo {
  IA16::CPUKind CPUKind;
  IA16InstrInfo InstrInfo;
  IA16TargetLowering TLInfo;
  IA16FrameLowering FrameLowering;
  IA16SelectionDAGInfo TSInfo;

public:
  IA16Subtarget(const Triple &TT, StringRef CPU, StringRef TuneCPU,
                StringRef FS, const TargetMachine &TM);

  IA16::CPUKind getCPUKind() const { return CPUKind; }
  IA16::CPUKind getTuneCPUKind() const { return IA16::parseCPU(getTuneCPU()); }
  bool is8086() const {
    return CPUKind == IA16::CPUKind::I8086 || CPUKind == IA16::CPUKind::I8088;
  }
  bool is186OrLater() const {
    return IA16::getCPUFeatures(CPUKind) & IA16::FeatureShiftImmediate;
  }
  bool is286() const { return CPUKind == IA16::CPUKind::I80286; }
  bool isProtectedMode() const {
    return getFeatureBits()[X86::IsProtectedMode];
  }

  const SelectionDAGTargetInfo *getSelectionDAGInfo() const override {
    return &TSInfo;
  }
  const IA16InstrInfo *getInstrInfo() const override { return &InstrInfo; }
  const IA16RegisterInfo *getRegisterInfo() const override {
    return &InstrInfo.getRegisterInfo();
  }
  const IA16TargetLowering *getTargetLowering() const override {
    return &TLInfo;
  }
  const IA16FrameLowering *getFrameLowering() const override {
    return &FrameLowering;
  }
};

} // end namespace llvm

#endif // LLVM_LIB_TARGET_IA16_IA16SUBTARGET_H
