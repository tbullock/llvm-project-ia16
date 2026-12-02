//===-- IA16TargetTransformInfo.cpp - IA-16 TTI
//-----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16TargetTransformInfo.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/IntrinsicInst.h"

using namespace llvm;

// Size uses instruction units, consistent with generic TTI, not encoded bytes.
// Speed uses relative work: expensive arithmetic is weighted above simple ALU
// operations. Neither latency nor throughput claims historical CPU cycles.
InstructionCost IA16TTIImpl::nativeShiftCost(uint32_t Amount,
                                             TTI::TargetCostKind Kind) const {
  if (Amount == 0)
    return 0;
  if (Amount == 1)
    return 1;
  if (ST->is186OrLater())
    return Kind == TTI::TCK_CodeSize ? 1 : 2;
  if (Amount < 4)
    return Amount;
  // MOV CL, imm; shift reg, CL. The latter has count-dependent work.
  return Kind == TTI::TCK_CodeSize ? 2 : Amount + 1;
}

InstructionCost IA16TTIImpl::helperCost(uint32_t ArgumentWords,
                                        TTI::TargetCostKind Kind) const {
  // Helpers use the model's code convention. The hidden result pointer and
  // result-buffer traffic are supplied by the arithmetic legalization caller.
  const bool Far = Model == CodeModel::Medium || Model == CodeModel::Large;
  return ArgumentWords * (Kind == TTI::TCK_CodeSize ? 1 : 2) + 2 +
         (ArgumentWords + (Far ? 2 : 1)) * wordTransferPenalty(Kind) +
         (Kind == TTI::TCK_CodeSize
              ? 0
              : (Far ? 2 : 1) * TTI::TCC_Expensive +
                    (Far && ST->isProtectedMode() ? TTI::TCC_Expensive : 0) +
                    2 * TTI::TCC_Expensive);
}

// Result values exceeding AX:DX use a hidden near stack-result pointer.
// Include its address and reloads, but not shared frame setup or helper bodies.
InstructionCost
IA16TTIImpl::legalizedHelperCost(uint32_t ArgumentWords, uint32_t ResultWords,
                                 TTI::TargetCostKind Kind) const {
  const bool Hidden = ResultWords > 2;
  return helperCost(ArgumentWords + Hidden, Kind) +
         (Hidden ? 1 + ResultWords * (Kind == TTI::TCK_CodeSize ? 1 : 2) +
                       ResultWords * wordTransferPenalty(Kind)
                 : 0);
}

InstructionCost IA16TTIImpl::getArithmeticInstrCost(
    unsigned Opcode, Type *Ty, TTI::TargetCostKind CostKind,
    TTI::OperandValueInfo Opd1Info, TTI::OperandValueInfo Opd2Info,
    ArrayRef<const Value *> Args, const Instruction *CxtI,
    const TargetLibraryInfo *TLibInfo, ArrayRef<const Value *> Scalars) const {
  if (isa<ScalableVectorType>(Ty))
    return InstructionCost::getInvalid();
  if (auto *VT = dyn_cast<FixedVectorType>(Ty)) {
    SmallVector<Type *> Types(Args.size(), Ty);
    return VT->getNumElements() *
               getArithmeticInstrCost(Opcode, VT->getElementType(), CostKind,
                                      Opd1Info, Opd2Info, {}, nullptr,
                                      TLibInfo) +
           getScalarizationOverhead(VT, Args, Types, CostKind);
  }
  if (Ty->isFloatTy() || Ty->isDoubleTy()) {
    if (Opcode == Instruction::FNeg)
      return 2; // materialize sign mask and XOR the high word
    if (Opcode == Instruction::FAdd || Opcode == Instruction::FSub ||
        Opcode == Instruction::FMul || Opcode == Instruction::FDiv) {
      const uint32_t Words = Ty->isFloatTy() ? 2 : 4;
      return legalizedHelperCost(2 * Words, Words, CostKind);
    }
  }
  const uint32_t Bits = Ty->getScalarSizeInBits();
  // Unusual integer widths retain the generic legalization model.
  if (!Ty->isIntegerTy() ||
      (Bits != 8 && Bits != 16 && Bits != 32 && Bits != 64))
    return BaseT::getArithmeticInstrCost(Opcode, Ty, CostKind, Opd1Info,
                                         Opd2Info, Args, CxtI, TLibInfo,
                                         Scalars);
  const uint32_t Words = divideCeil(Bits, uint32_t(16));
  const bool Size = CostKind == TTI::TCK_CodeSize;
  const Value *RHS = Args.size() == 2 ? Args[1] : nullptr;
  if (!RHS && CxtI && CxtI->getOpcode() == Opcode)
    RHS = CxtI->getOperand(1);
  const auto *ConstantRHS = dyn_cast_or_null<ConstantInt>(RHS);
  // Ordinary unsigned power-of-two arithmetic is lowered to shifts/masks.
  if (ConstantRHS && ConstantRHS->getValue().isPowerOf2()) {
    const uint32_t Log = ConstantRHS->getValue().exactLogBase2();
    if (Opcode == Instruction::Mul || Opcode == Instruction::UDiv) {
      const Value *ShiftArgs[] = {nullptr, ConstantInt::get(Ty, Log)};
      return getArithmeticInstrCost(
          Opcode == Instruction::Mul ? Instruction::Shl : Instruction::LShr, Ty,
          CostKind, Opd1Info, Opd2Info, ShiftArgs, nullptr, TLibInfo);
    }
    if (Opcode == Instruction::URem)
      return Log == 0 ? 0 : Words;
  }
  switch (Opcode) {
  default:
    return BaseT::getArithmeticInstrCost(Opcode, Ty, CostKind, Opd1Info,
                                         Opd2Info, Args, CxtI, TLibInfo,
                                         Scalars);
  case Instruction::Add:
  case Instruction::Sub:
  case Instruction::And:
  case Instruction::Or:
  case Instruction::Xor:
    // ADD/ADC and SUB/SBB preserve carry directly between words.
    return Words;
  case Instruction::Mul: {
    if (Size && Bits == 16 && ConstantRHS) {
      const APInt &Coefficient = ConstantRHS->getValue();
      if (const uint32_t Shift = IA16TargetLowering::getWordMultiplyShift(
              *ST, Caller, Coefficient))
        // Count the shift sequence and addition. Negation is currently a
        // zero materialization and subtraction. Allocation copies may coalesce.
        return nativeShiftCost(Shift, CostKind) + 1 +
               (Coefficient.isNegative() ? 2 : 0);
    }
    const uint32_t Mul = Size ? 1 : TTI::TCC_Expensive;
    if (Bits == 64)
      return helperCost(2 * Words + 1, CostKind) + 1 + Words * (Size ? 1 : 2) +
             Words * wordTransferPenalty(CostKind);
    if (Bits == 32)
      return 3 * Mul + 2; // low/high product, two cross products and adds
    return Mul + (Bits == 8 ? 4 : 0); // two expanded byte zero extensions
  }
  case Instruction::SDiv:
  case Instruction::UDiv:
  case Instruction::SRem:
  case Instruction::URem: {
    const bool Signed =
        Opcode == Instruction::SDiv || Opcode == Instruction::SRem;
    const unsigned ISDOpcode = TLI->InstructionOpcodeToISD(Opcode);
    if (Bits > 16 ||
        TLI->getOperationAction(ISDOpcode, MVT::i16) == TargetLowering::LibCall)
      return helperCost(2 * Words + (Bits == 64), CostKind) +
             (Bits == 64 ? 1 + Words * (Size ? 1 : 2) +
                               Words * wordTransferPenalty(CostKind)
                         : 0) +
             (Bits == 8 ? (Signed ? 10 : 4) : 0);
    // Dividend high word setup, DIV/IDIV; bytes first extend both operands.
    return (Size ? 2 : 1 + 2 * TTI::TCC_Expensive) +
           (Bits == 8 ? (Signed ? 10 : 4) : 0);
  }
  case Instruction::Shl:
  case Instruction::LShr:
  case Instruction::AShr: {
    const auto *CI = ConstantRHS;
    if (!CI) {
      if (Bits <= 16)
        return Size ? 2 : 1 + TTI::TCC_Expensive; // CL copy and shift
      if (Bits == 32)
        return helperCost(3, CostKind);
      // Generic wide variable expansion uses a stack temporary, dynamic word
      // indexing, per-word shifts and joins, rather than a single native shift.
      return Words * (Size ? 12 : 16);
    }
    if (CI->getValue().uge(Bits))
      return 0; // poison result
    const uint32_t Amount = CI->getZExtValue();
    if (Bits <= 16)
      return nativeShiftCost(Amount, CostKind);
    if (Amount == 0)
      return 0;
    const uint32_t Whole = Amount / 16;
    const uint32_t Part = Amount % 16;
    const uint32_t Remaining = Words - Whole;
    // Whole-word movement is free before allocation; new zero/sign words need
    // one materialization. A partial shift joins adjacent source words.
    InstructionCost Fill = Whole == 0 ? 0 : 1;
    if (Opcode == Instruction::AShr && Whole != 0)
      Fill = nativeShiftCost(15, CostKind);
    if (Part == 0)
      return Fill;
    return Fill + Remaining * nativeShiftCost(Part, CostKind) +
           (Remaining - 1) * (nativeShiftCost(16 - Part, CostKind) + 1);
  }
  }
}

InstructionCost IA16TTIImpl::getCastInstrCost(unsigned Opcode, Type *Dst,
                                              Type *Src,
                                              TTI::CastContextHint CCH,
                                              TTI::TargetCostKind CostKind,
                                              const Instruction *I) const {
  const bool SrcFP = Src->isFloatTy() || Src->isDoubleTy();
  const bool DstFP = Dst->isFloatTy() || Dst->isDoubleTy();
  auto IntegerWidth = [](Type *Ty) {
    return Ty->isIntegerTy(8) || Ty->isIntegerTy(16) || Ty->isIntegerTy(32) ||
           Ty->isIntegerTy(64);
  };
  if ((Opcode == Instruction::FPExt && Src->isFloatTy() && Dst->isDoubleTy()) ||
      (Opcode == Instruction::FPTrunc && Src->isDoubleTy() && Dst->isFloatTy()))
    return legalizedHelperCost(Src->isFloatTy() ? 2 : 4,
                               Dst->isFloatTy() ? 2 : 4, CostKind);
  if ((Opcode == Instruction::FPToSI || Opcode == Instruction::FPToUI) &&
      SrcFP && IntegerWidth(Dst))
    return legalizedHelperCost(Src->isFloatTy() ? 2 : 4,
                               Dst->isIntegerTy(64) ? 4 : 2, CostKind) +
           (Dst->isIntegerTy(8) ? 1 : 0); // byte-register copy may coalesce
  if ((Opcode == Instruction::SIToFP || Opcode == Instruction::UIToFP) &&
      IntegerWidth(Src) && DstFP) {
    InstructionCost Extend = 0;
    if (Src->getIntegerBitWidth() < 32) {
      const bool Signed = Opcode == Instruction::SIToFP;
      Extend = getCastInstrCost(Signed ? Instruction::SExt : Instruction::ZExt,
                                Type::getInt32Ty(Src->getContext()), Src, CCH,
                                CostKind);
      if (Signed)
        Extend += 1; // preserve the low argument word before deriving its sign
    }
    return Extend + legalizedHelperCost(Src->isIntegerTy(64) ? 4 : 2,
                                        Dst->isFloatTy() ? 2 : 4, CostKind);
  }
  if (!Src->isIntegerTy() || !Dst->isIntegerTy())
    return BaseT::getCastInstrCost(Opcode, Dst, Src, CCH, CostKind, I);
  const uint32_t SrcBits = Src->getIntegerBitWidth();
  const uint32_t DstBits = Dst->getIntegerBitWidth();
  auto Supported = [](uint32_t Bits) {
    return Bits == 8 || Bits == 16 || Bits == 32 || Bits == 64;
  };
  if (!Supported(SrcBits) || !Supported(DstBits))
    return BaseT::getCastInstrCost(Opcode, Dst, Src, CCH, CostKind, I);
  if (Opcode == Instruction::Trunc)
    return DstBits == 8 ? 1 : 0; // byte-addressable register constraint
  if (Opcode != Instruction::ZExt && Opcode != Instruction::SExt)
    return BaseT::getCastInstrCost(Opcode, Dst, Src, CCH, CostKind, I);
  InstructionCost Cost =
      SrcBits == 8 ? (Opcode == Instruction::SExt ? 5 : 2) : 0;
  if (DstBits > 16 && DstBits > SrcBits)
    Cost += Opcode == Instruction::ZExt ? InstructionCost(1)
                                        : nativeShiftCost(15, CostKind);
  return Cost;
}

InstructionCost IA16TTIImpl::getMemoryOpCost(unsigned Opcode, Type *Src,
                                             Align Alignment,
                                             unsigned AddressSpace,
                                             TTI::TargetCostKind Kind,
                                             TTI::OperandValueInfo OpInfo,
                                             const Instruction *I) const {
  const Value *Ptr = nullptr;
  if (auto *L = dyn_cast_or_null<LoadInst>(I))
    Ptr = L->getPointerOperand();
  else if (auto *S = dyn_cast_or_null<StoreInst>(I))
    Ptr = S->getPointerOperand();
  return memoryCost(Opcode, Src, Alignment, AddressSpace, Kind, OpInfo, I, Ptr);
}

InstructionCost IA16TTIImpl::memoryCost(unsigned Opcode, Type *Src,
                                        Align Alignment, unsigned AddressSpace,
                                        TTI::TargetCostKind Kind,
                                        TTI::OperandValueInfo OpInfo,
                                        const Instruction *I,
                                        const Value *Ptr) const {
  if (isa<ScalableVectorType>(Src))
    return InstructionCost::getInvalid();
  if (auto *VT = dyn_cast<FixedVectorType>(Src))
    return VT->getNumElements() * getMemoryOpCost(Opcode, VT->getElementType(),
                                                  Alignment, AddressSpace, Kind,
                                                  OpInfo) +
           getScalarizationOverhead(VT, Opcode == Instruction::Load,
                                    Opcode == Instruction::Store, Kind);
  if (!Src->isSized())
    return BaseT::getMemoryOpCost(Opcode, Src, Alignment, AddressSpace, Kind,
                                  OpInfo, I);
  const uint64_t Bits = getDataLayout().getTypeSizeInBits(Src).getFixedValue();
  if ((Opcode != Instruction::Load && Opcode != Instruction::Store) ||
      AddressSpace > 3 ||
      (!Src->isIntegerTy() && !Src->isFloatingPointTy() &&
       !Src->isPointerTy()) ||
      (Bits != 8 && Bits != 16 && Bits != 32 && Bits != 64))
    return BaseT::getMemoryOpCost(Opcode, Src, Alignment, AddressSpace, Kind,
                                  OpInfo, I);
  if (AddressSpace == 2 && ST->isProtectedMode())
    return InstructionCost::getInvalid(); // protected huge costs are not
                                          // modeled
  const bool Size = Kind == TTI::TCK_CodeSize;
  const bool Far = AddressSpace == 1 || AddressSpace == 2;
  const uint32_t Words = divideCeil(Bits, uint32_t(16));
  // Globals and frame indices can fold split displacements. General register
  // addresses retain a conservative cost: this query does not know whether a
  // selected address will be a single-use near add with a short displacement.
  // Equal IR pointers do not prove post-RA ES reuse.
  const bool Folded = Ptr && (isa<GlobalValue>(Ptr) || isa<AllocaInst>(Ptr));
  if (Far) {
    // Each pseudo is PUSH ES; MOV segment, ES; access; POP ES. Protected
    // selector loading adds validation work, not another instruction.
    InstructionCost Cost =
        Words * (Size ? 4 : 7 + (ST->isProtectedMode() ? 4 : 0));
    // Two word stack transfers for saving/restoring ES per fragment; the
    // data access adds a word transfer only for a word fragment. Alignment of
    // dynamic far offsets is unknown, so this uses nominal aligned traffic.
    Cost += Words * (2 + (Bits > 8)) * wordTransferPenalty(Kind);
    Cost += (Folded ? 2 : 0) + (Words - 1) * 4;
    return Cost;
  }
  if (Bits > 8 && Alignment < Align(2)) {
    // Generic legalization byte-splits near/SS words. Loads zero-extend two
    // bytes, shift the high byte, and OR. Stores shift and truncate instead.
    InstructionCost PerWord = (Size ? 2 : 4) + nativeShiftCost(8, Kind);
    PerWord += Opcode == Instruction::Load ? 5 : 2;
    return Words * PerWord + (Folded ? 0 : (2 * Words - 1) * 2);
  }
  return Words * (Size ? 1 : 2) + (Folded ? 0 : (Words - 1) * 2) +
         (Bits > 8 ? Words * wordTransferPenalty(Kind) : 0);
}

InstructionCost IA16TTIImpl::callCost(Function *F, Type *RetTy,
                                      ArrayRef<Type *> Tys,
                                      TTI::TargetCostKind Kind,
                                      const CallBase *CB,
                                      ArrayRef<const Value *> Operands) const {
  const bool Size = Kind == TTI::TCK_CodeSize;
  const bool Direct = F != nullptr;
  // The type-only interface has no indirect callee address space. Use the
  // conservative far sequence rather than infer one from the caller's model.
  const Value *Callee =
      CB ? Operands[CB->getCalledOperandUse().getOperandNo()] : F;
  const bool Far =
      Callee ? Callee->getType()->getPointerAddressSpace() == 5 : true;
  const CallingConv::ID CC = CB  ? CB->getCallingConv()
                             : F ? F->getCallingConv()
                                 : CallingConv::C;
  const bool VarArg = CB  ? CB->getFunctionType()->isVarArg()
                      : F ? F->isVarArg()
                          : true;
  if (CC != CallingConv::C && CC != CallingConv::Fast &&
      CC != CallingConv::X86_StdCall && CC != CallingConv::X86_RegCall)
    return InstructionCost::getInvalid();
  auto WordsFor = [&](Type *Ty) -> uint64_t {
    if (!Ty->isSized() || Ty->isScalableTy())
      return 0;
    return divideCeil(getDataLayout().getTypeAllocSize(Ty).getFixedValue(),
                      uint64_t(2));
  };
  uint64_t StackWords = 0;
  uint32_t RegWords = 0;
  bool UseRegs = CC == CallingConv::X86_RegCall && !VarArg;
  InstructionCost Transport = 0;
  // Generic call lowering demotes results exceeding AX:DX through a hidden
  // near stack-result pointer, then reloads the legalized words.
  if (RetTy->isAggregateType())
    return InstructionCost::getInvalid();
  const uint64_t ResultWords = RetTy->isVoidTy() ? 0 : WordsFor(RetTy);
  if (!RetTy->isVoidTy() && ResultWords == 0)
    return InstructionCost::getInvalid();
  if (ResultWords > 2) {
    StackWords = UseRegs ? 0 : 1;
    RegWords = UseRegs ? 1 : 0;
    Transport += 1 + RegWords + ResultWords * (Size ? 1 : 2) +
                 ResultWords * wordTransferPenalty(Kind);
  }
  for (auto [Index, Ty] : enumerate(Tys)) {
    const bool ByVal = CB ? CB->paramHasAttr(Index, Attribute::ByVal)
                          : F && Index < F->arg_size() &&
                                F->hasParamAttribute(Index, Attribute::ByVal);
    Type *Payload = ByVal ? (CB ? CB->getParamByValType(Index)
                                : F->getParamByValType(Index))
                          : Ty;
    if (!ByVal && Ty->isAggregateType())
      return InstructionCost::getInvalid();
    const uint64_t Words = WordsFor(Payload);
    if (Words == 0)
      return InstructionCost::getInvalid();
    const bool InReg = CB ? CB->paramHasAttr(Index, Attribute::InReg)
                          : F && Index < F->arg_size() &&
                                F->hasParamAttribute(Index, Attribute::InReg);
    if (UseRegs && !ByVal && Words <= 2 && RegWords + Words <= 3 &&
        (Words != 2 || RegWords == 0 || InReg)) {
      RegWords += Words;
      Transport += Words; // nominal ABI register copies; these may coalesce
    } else {
      UseRegs = false; // whole arguments, no later register reassignment
      StackWords += Words;
    }
    if (ByVal) {
      Transport += Words * (Size ? 1 : 2); // caller's payload loads
      Transport +=
          (getDataLayout().getTypeAllocSize(Payload).getFixedValue() / 2) *
          wordTransferPenalty(Kind);
      const Value *Ptr =
          CB ? Operands[CB->getArgOperandUse(Index).getOperandNo()] : nullptr;
      if (!Ptr || (!isa<GlobalValue>(Ptr) && !isa<AllocaInst>(Ptr)))
        Transport += (Words - 1) * 2; // explicit split-address MOV and ADD
      if (getDataLayout().getTypeAllocSize(Payload).getFixedValue() % 2)
        Transport += 2; // zero extend the final unpadded source byte
    } else if (Ty->isIntegerTy(8)) {
      const bool Signed = CB ? CB->paramHasAttr(Index, Attribute::SExt)
                             : F && Index < F->arg_size() &&
                                   F->hasParamAttribute(Index, Attribute::SExt);
      Transport += Signed ? 5 : 2;
    }
  }
  if (StackWords > 32765)
    return InstructionCost::getInvalid();
  // CALL/LCALL itself, plus two pointer stores for indirect far calls.
  InstructionCost Cost = Size ? 1 : (Far ? 2 : 1) * TTI::TCC_Expensive;
  if (!Direct)
    Cost += Far ? (Size ? 2 : 5) : (Size ? 0 : 1);
  if (Direct && Far && Model == CodeModel::Tiny)
    Cost += 1; // PUSH CS before the near CALL
  if (!Size && Far && ST->isProtectedMode() &&
      !(Direct && Model == CodeModel::Tiny))
    Cost += TTI::TCC_Expensive; // selector validation, not measured cycles
  // Return address pushes and stack arguments are distinct from the callee
  // body/return. Indirect far calls store and read both pointer words.
  // Tiny's PUSH CS plus near CALL also pushes two words in total.
  Cost += (StackWords + (Far ? 2 : 1) + (!Direct && Far ? 4 : 0)) *
          wordTransferPenalty(Kind);
  Cost += Transport + StackWords * (Size ? 1 : 2);
  if (StackWords != 0 && (VarArg || (CC != CallingConv::X86_StdCall &&
                                     CC != CallingConv::X86_RegCall)))
    Cost += 1; // caller stack cleanup
  // The callee body, return and shared function frame are separate costs.
  // A tail marker alone is not proof of the narrow post-lowering tail transfer.
  return Cost;
}

InstructionCost IA16TTIImpl::getCallInstrCost(Function *F, Type *RetTy,
                                              ArrayRef<Type *> Tys,
                                              TTI::TargetCostKind Kind) const {
  if (F && F->isIntrinsic())
    return BaseT::getCallInstrCost(F, RetTy, Tys, Kind);
  return callCost(F, RetTy, Tys, Kind);
}

InstructionCost
IA16TTIImpl::getInstructionCost(const User *U, ArrayRef<const Value *> Operands,
                                TTI::TargetCostKind Kind) const {
  if (auto *L = dyn_cast<LoadInst>(U)) {
    Type *Ty = L->getType();
    // Retain the normal cost-model estimate for a folded truncating load.
    if (Kind == TTI::TCK_CodeSize && L->hasOneUse() && !Ty->isVectorTy())
      if (auto *Trunc = dyn_cast<TruncInst>(*L->user_begin()))
        Ty = Trunc->getDestTy();
    return memoryCost(Instruction::Load, Ty, L->getAlign(),
                      L->getPointerAddressSpace(), Kind,
                      {TTI::OK_AnyValue, TTI::OP_None}, L,
                      Operands[LoadInst::getPointerOperandIndex()]);
  }
  if (auto *S = dyn_cast<StoreInst>(U))
    return memoryCost(Instruction::Store, Operands[0]->getType(), S->getAlign(),
                      S->getPointerAddressSpace(), Kind,
                      TTI::getOperandInfo(Operands[0]), S,
                      Operands[StoreInst::getPointerOperandIndex()]);
  if (auto *CB = dyn_cast<CallBase>(U); CB && !isa<IntrinsicInst>(CB)) {
    if (CB->isInlineAsm() || !isa<CallInst>(CB))
      return InstructionCost::getInvalid();
    SmallVector<Type *, 8> Tys;
    for (const Use &Arg : CB->args())
      Tys.push_back(Arg->getType());
    const Value *Callee = Operands[CB->getCalledOperandUse().getOperandNo()];
    Function *F =
        const_cast<Function *>(dyn_cast<Function>(Callee->stripPointerCasts()));
    return callCost(F, CB->getType(), Tys, Kind, CB, Operands);
  }
  return BaseT::getInstructionCost(U, Operands, Kind);
}

InstructionCost IA16TTIImpl::getCFInstrCost(unsigned Opcode,
                                            TTI::TargetCostKind Kind,
                                            const Instruction *I) const {
  if (Opcode != Instruction::Ret)
    return BaseT::getCFInstrCost(Opcode, Kind, I);
  const Function &F = I ? *I->getFunction() : Caller;
  if (Kind == TTI::TCK_CodeSize)
    return 1;
  const bool Interrupt = F.hasFnAttribute("ia16-interrupt");
  const bool Far = F.getAddressSpace() == 5;
  const uint32_t Words = Interrupt ? 3 : Far ? 2 : 1;
  // Nominal same-privilege selector work; shared interrupt frame setup and
  // DS preservation are outside this IR return instruction.
  const uint32_t SelectorWork =
      ST->isProtectedMode() && (Far || Interrupt) ? TTI::TCC_Expensive : 0;
  return SelectorWork +
         (Interrupt ? 3 * TTI::TCC_Expensive
          : Far     ? TTI::TCC_Expensive
                    : 2) +
         Words * wordTransferPenalty(Kind);
}
