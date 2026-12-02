//===-- IA16TargetTransformInfo.h - IA-16 TTI --------------------*- C++
//-*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_IA16_IA16TARGETTRANSFORMINFO_H
#define LLVM_LIB_TARGET_IA16_IA16TARGETTRANSFORMINFO_H

#include "IA16TargetMachine.h"
#include "llvm/CodeGen/BasicTTIImpl.h"

namespace llvm {

class IA16TTIImpl final : public BasicTTIImplBase<IA16TTIImpl> {
  using BaseT = BasicTTIImplBase<IA16TTIImpl>;
  using TTI = TargetTransformInfo;
  friend BaseT;

  const Function &Caller;
  const CodeModel::Model Model;
  const IA16Subtarget *ST;
  const IA16TargetLowering *TLI;
  const IA16Subtarget *getST() const { return ST; }
  const IA16TargetLowering *getTLI() const { return TLI; }

  // Extra relative work for a word transfer over an 8088/80188 byte bus. This
  // is independent of instruction legality and is never charged to code size.
  uint32_t wordTransferPenalty(TTI::TargetCostKind Kind) const {
    return Kind != TTI::TCK_CodeSize &&
           (ST->getTuneCPUKind() == IA16::CPUKind::I8088 ||
            ST->getTuneCPUKind() == IA16::CPUKind::I80188);
  }
  InstructionCost nativeShiftCost(uint32_t Amount,
                                  TTI::TargetCostKind Kind) const;
  InstructionCost memoryCost(unsigned Opcode, Type *Src, Align Alignment,
                             unsigned AddressSpace, TTI::TargetCostKind Kind,
                             TTI::OperandValueInfo OpInfo, const Instruction *I,
                             const Value *Ptr) const;
  InstructionCost callCost(Function *F, Type *RetTy, ArrayRef<Type *> Tys,
                           TTI::TargetCostKind Kind,
                           const CallBase *CB = nullptr,
                           ArrayRef<const Value *> Operands = {}) const;
  InstructionCost legalizedHelperCost(uint32_t ArgumentWords,
                                      uint32_t ResultWords,
                                      TTI::TargetCostKind Kind) const;
  InstructionCost helperCost(uint32_t ArgumentWords,
                             TTI::TargetCostKind Kind) const;

public:
  explicit IA16TTIImpl(const IA16TargetMachine *TM, const Function &F)
      : BaseT(TM, F.getDataLayout()), Caller(F), Model(TM->getCodeModel()),
        ST(TM->getSubtargetImpl(F)), TLI(ST->getTargetLowering()) {}

  TypeSize getRegisterBitWidth(TTI::RegisterKind K) const override {
    return TypeSize::getFixed(K == TTI::RGK_Scalar ? 16 : 0);
  }
  unsigned getNumberOfRegisters(unsigned ClassID) const override {
    return ClassID == 0 ? 4 : 0;
  }

  InstructionCost getMemoryOpCost(
      unsigned Opcode, Type *Src, Align Alignment, unsigned AddressSpace,
      TTI::TargetCostKind CostKind,
      TTI::OperandValueInfo OpInfo = {TTI::OK_AnyValue, TTI::OP_None},
      const Instruction *I = nullptr) const override;

  InstructionCost getCallInstrCost(Function *F, Type *RetTy,
                                   ArrayRef<Type *> Tys,
                                   TTI::TargetCostKind Kind) const override;
  InstructionCost getInstructionCost(const User *U,
                                     ArrayRef<const Value *> Operands,
                                     TTI::TargetCostKind Kind) const override;
  InstructionCost getCFInstrCost(unsigned Opcode, TTI::TargetCostKind Kind,
                                 const Instruction *I = nullptr) const override;

  InstructionCost getArithmeticInstrCost(
      unsigned Opcode, Type *Ty, TTI::TargetCostKind CostKind,
      TTI::OperandValueInfo Opd1Info = {TTI::OK_AnyValue, TTI::OP_None},
      TTI::OperandValueInfo Opd2Info = {TTI::OK_AnyValue, TTI::OP_None},
      ArrayRef<const Value *> Args = {}, const Instruction *CxtI = nullptr,
      const TargetLibraryInfo *TLibInfo = nullptr,
      ArrayRef<const Value *> Scalars = {}) const override;

  InstructionCost
  getCastInstrCost(unsigned Opcode, Type *Dst, Type *Src,
                   TTI::CastContextHint CCH, TTI::TargetCostKind CostKind,
                   const Instruction *I = nullptr) const override;
};

} // namespace llvm
#endif
