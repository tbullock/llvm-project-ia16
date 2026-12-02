//===-- IA16ISelLowering.cpp - IA-16 DAG lowering -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16ISelLowering.h"
#include "IA16MachineFunctionInfo.h"
#include "IA16Subtarget.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/StringSwitch.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineOperand.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/IA16ABI.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Module.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Target/TargetMachine.h"
#include <cstdint>
#include <iterator>

using namespace llvm;

TargetLowering::ConstraintType
IA16TargetLowering::getConstraintType(StringRef Constraint) const {
  if (Constraint == "q" || Constraint == "R" || Constraint == "A")
    return C_RegisterClass;
  return TargetLowering::getConstraintType(Constraint);
}

std::pair<unsigned, const TargetRegisterClass *>
IA16TargetLowering::getRegForInlineAsmConstraint(const TargetRegisterInfo *TRI,
                                                 StringRef Constraint,
                                                 MVT VT) const {
  if (Constraint == "A" && (VT == MVT::i32 || VT == MVT::i16))
    return {X86::AX, &X86::IA16_GR16_ADRegClass};
  if (Constraint == "r" || Constraint == "R" || Constraint == "q") {
    if (VT == MVT::i8)
      return {0, &X86::IA16_GR8RegClass};
    if (VT == MVT::i16)
      return {0, Constraint == "q" ? &X86::IA16_GR16_ABCDRegClass
                                   : &X86::IA16_GR16RegClass};
    return {0, nullptr};
  }
  // GCC's word-register spelling selects the low byte for byte operands.
  if (VT == MVT::i8) {
    unsigned Reg = StringSwitch<unsigned>(Constraint)
                       .Case("{ax}", X86::AL)
                       .Case("{bx}", X86::BL)
                       .Case("{cx}", X86::CL)
                       .Case("{dx}", X86::DL)
                       .Default(0);
    if (Reg)
      return {Reg, &X86::IA16_GR8RegClass};
  }
  return TargetLowering::getRegForInlineAsmConstraint(TRI, Constraint, VT);
}

void IA16TargetLowering::LowerAsmOperandForConstraint(SDValue Op,
                                                      StringRef Constraint,
                                                      std::vector<SDValue> &Ops,
                                                      SelectionDAG &DAG) const {
  if (Constraint == "I" || Constraint == "J" || Constraint == "K" ||
      Constraint == "L") {
    auto *C = dyn_cast<ConstantSDNode>(Op);
    if (!C)
      return;
    int64_t Value = Constraint == "L" ? C->getZExtValue() : C->getSExtValue();
    bool Valid = Constraint == "I"   ? Value >= 0 && Value <= 31
                 : Constraint == "J" ? Value == 0
                 : Constraint == "K" ? Value >= -128 && Value <= 127
                                     : C->getZExtValue() <= 255;
    if (Valid)
      Ops.push_back(DAG.getTargetConstant(Value, SDLoc(Op), MVT::i64));
    return;
  }
  TargetLowering::LowerAsmOperandForConstraint(Op, Constraint, Ops, DAG);
}

static bool isSupportedIA16CallingConv(CallingConv::ID CallConv) {
  return CallConv == CallingConv::C || CallConv == CallingConv::Fast ||
         CallConv == CallingConv::X86_StdCall ||
         CallConv == CallingConv::X86_RegCall;
}

// Assign whole original arguments before legalization splits their words.
// Scalars of two words require AX:DX. A frontend-marked complete aggregate
// payload may also use DX:CX. No argument is split between registers and stack.
// Once an argument cannot fit, all following arguments remain on the stack.
template <typename ArgT>
static SmallVector<MCPhysReg>
argumentRegisters(ArrayRef<ArgT> Args, CallingConv::ID CC, bool IsVarArg) {
  SmallVector<MCPhysReg> Regs(Args.size(), 0);
  if (CC != CallingConv::X86_RegCall || IsVarArg)
    return Regs;
  const MCPhysReg Available[] = {X86::AX, X86::DX, X86::CX};
  unsigned Next = 0;
  for (unsigned I = 0; I < Args.size();) {
    unsigned End = I + 1;
    while (End < Args.size() &&
           Args[End].OrigArgIndex == Args[I].OrigArgIndex &&
           Args[End].PartOffset != 0)
      ++End;
    unsigned Words = End - I;
    if (Args[I].Flags.isByVal() || Words > 2 || Next + Words > 3 ||
        (Words == 2 && Next != 0 && !Args[I].Flags.isInReg()))
      break;
    for (; I < End; ++I)
      Regs[I] = Available[Next++];
  }
  return Regs;
}

static bool calleePops(CallingConv::ID CC, bool IsVarArg) {
  return !IsVarArg &&
         (CC == CallingConv::X86_StdCall || CC == CallingConv::X86_RegCall);
}

// A sibling transfer reuses the caller-owned argument area and its original
// near return address. Admit only the identical scalar stack ABI, with no
// exposed local frame. Register allocation may still create ordinary spills;
// PEI restores those and the callee saves before the tail-return terminator.
static bool canTailTransfer(const TargetLowering::CallLoweringInfo &CLI,
                            uint64_t StackBytes) {
  const MachineFunction &MF = CLI.DAG.getMachineFunction();
  const Function &Caller = MF.getFunction();
  auto IsStackCC = [](CallingConv::ID CC) {
    return CC == CallingConv::C || CC == CallingConv::Fast;
  };
  const auto *GA = dyn_cast<GlobalAddressSDNode>(CLI.Callee);
  const auto *Callee = GA ? dyn_cast<Function>(GA->getGlobal()) : nullptr;
  if (!CLI.IsTailCall || !CLI.CB || !Callee || GA->getOffset() != 0 ||
      !IsStackCC(Caller.getCallingConv()) || !IsStackCC(CLI.CallConv) ||
      Callee->getCallingConv() != CLI.CallConv ||
      CLI.CB->getFunctionType() != Callee->getFunctionType() ||
      Caller.getAddressSpace() != 4 || Callee->getAddressSpace() != 4 ||
      CLI.Callee.getValueType() != MVT::i16 || CLI.IsVarArg ||
      Caller.isVarArg() || Callee->isVarArg() ||
      Caller.hasFnAttribute("ia16-interrupt") ||
      Callee->hasFnAttribute("ia16-interrupt") ||
      Caller.hasFnAttribute(Attribute::Naked) ||
      Caller.hasFnAttribute(Attribute::ReturnsTwice) ||
      Caller.hasStructRetAttr() || Callee->hasStructRetAttr() ||
      CLI.IsPreallocated || CLI.IsPatchPoint || CLI.IsConvergent ||
      CLI.CB->hasOperandBundles() ||
      StackBytes >
          MF.getInfo<IA16MachineFunctionInfo>()->getIncomingStackBytes())
    return false;
  Type *RetTy = Caller.getReturnType();
  if (RetTy != CLI.OrigRetTy || RetTy != Callee->getReturnType() ||
      !(RetTy->isVoidTy() || RetTy->isIntegerTy(8) || RetTy->isIntegerTy(16) ||
        RetTy->isIntegerTy(32)))
    return false;
  for (Attribute::AttrKind Kind :
       {Attribute::SExt, Attribute::ZExt, Attribute::InReg})
    if (Caller.hasRetAttribute(Kind) != CLI.CB->hasRetAttr(Kind) ||
        Caller.hasRetAttribute(Kind) != Callee->hasRetAttribute(Kind))
      return false;
  for (const Argument &Arg : Caller.args())
    if (!Arg.getType()->isIntegerTy() || Arg.hasAttribute(Attribute::InReg))
      return false;
  for (const auto &Arg : CLI.Args)
    if (!Arg.Ty->isIntegerTy())
      return false;
  for (const ISD::OutputArg &Arg : CLI.Outs) {
    const auto &F = Arg.Flags;
    if (F.isByVal() || F.isSRet() || F.isByRef() || F.isInAlloca() ||
        F.isPreallocated() || F.isNest() || F.isInReg() || F.isSwiftSelf() ||
        F.isSwiftError() || F.isSwiftAsync())
      return false;
  }
  for (const BasicBlock &BB : Caller)
    for (const Instruction &I : BB) {
      if (isa<AllocaInst>(I))
        return false;
      if (const auto *CB = dyn_cast<CallBase>(&I))
        if (CB->isInlineAsm() || CB->hasFnAttr(Attribute::ReturnsTwice) ||
            (CB->getCalledFunction() && CB->getCalledFunction()->isIntrinsic()))
          return false;
    }
  return true;
}

IA16TargetLowering::IA16TargetLowering(const TargetMachine &TM,
                                       const IA16Subtarget &STI)
    : TargetLowering(TM, STI) {
  addRegisterClass(MVT::i8, &X86::IA16_GR8RegClass);
  addRegisterClass(MVT::i16, &X86::IA16_GR16RegClass);
  computeRegisterProperties(STI.getRegisterInfo());

  setStackPointerRegisterToSaveRestore(X86::SP);
  setBooleanContents(ZeroOrOneBooleanContent);
  setBooleanVectorContents(ZeroOrOneBooleanContent);
  setMinFunctionAlignment(Align(1));
  setPrefFunctionAlignment(Align(1));
  setMaxAtomicSizeInBitsSupported(0);

  // A resumable breakpoint is available on every supported IA-16 CPU.
  // Keep DEBUGTRAP out of the generic TRAP/libcall expansion.
  setOperationAction(ISD::DEBUGTRAP, MVT::Other, Legal);

  setOperationAction(ISD::SIGN_EXTEND_INREG, MVT::i1, Expand);
  setOperationAction(ISD::SIGN_EXTEND_INREG, MVT::i8, Expand);
  setOperationAction(ISD::ROTL, MVT::i8, Expand);
  setOperationAction(ISD::ROTR, MVT::i8, Expand);
  setOperationAction(ISD::ROTL, MVT::i16, Expand);
  setOperationAction(ISD::ROTR, MVT::i16, Expand);
  setOperationAction(ISD::BR_JT, MVT::Other, Expand);
  setOperationAction(ISD::BRCOND, MVT::Other, Expand);
  setOperationAction(ISD::BR_CC, MVT::i16, Legal);
  setOperationAction(ISD::SELECT, MVT::i8, Expand);
  setOperationAction(ISD::SELECT, MVT::i16, Expand);
  // The branch/PHI select pseudo carries word registers. Legalization
  // promotes byte results while retaining the comparison's signedness.
  setOperationAction(ISD::SELECT_CC, MVT::i8, Promote);
  // Promoted byte selects can feed a truncating word-to-byte store. Expand
  // that store through the explicit TRUNCATE selector, which constrains the
  // word to AX/BX/CX/DX before extracting its low byte. Generic MOV8 selection
  // otherwise inserts a word-to-byte COPY from SI/DI (no 8086 byte register).
  setTruncStoreAction(MVT::i16, MVT::i8, Expand);
  for (MVT VT : {MVT::i8, MVT::i16})
    for (unsigned Ext : {ISD::EXTLOAD, ISD::ZEXTLOAD, ISD::SEXTLOAD})
      setLoadExtAction(Ext, VT, MVT::i1, Promote);
  // Selection handles word multiplication. Preserve the low byte by
  // multiplying promoted operands and truncating the word result.
  setOperationAction(ISD::MUL, MVT::i8, Promote);
  // Division selection consumes a word dividend and divisor. Do not leave the
  // byte operations legal merely because byte registers exist.
  for (unsigned Op :
       {ISD::SDIV, ISD::UDIV, ISD::SREM, ISD::UREM, ISD::SDIVREM, ISD::UDIVREM})
    setOperationAction(Op, MVT::i8, Promote);
  // The IA-16 selector handles the native word low/high multiply pair but not
  // the byte pair. Constant division can produce byte MULHU after range
  // narrowing; its generic expansion uses UMUL_LOHI. Promote both byte pairs
  // to a word product and extract the original byte halves there.
  setOperationAction(ISD::UMUL_LOHI, MVT::i8, Promote);
  setOperationAction(ISD::SMUL_LOHI, MVT::i8, Promote);
  setOperationAction(ISD::MULHU, MVT::i8, Expand);
  setOperationAction(ISD::MULHS, MVT::i8, Expand);
  setOperationAction(ISD::SHL_PARTS, MVT::i16, Expand);
  setOperationAction(ISD::SRL_PARTS, MVT::i16, Expand);
  setOperationAction(ISD::SRA_PARTS, MVT::i16, Expand);
  // The implemented upstream integer legalizer can keep multiword carry in
  // Glue when ADDC/ADDE (or SUBC/SUBE) are legal. Native ADD/ADC and SUB/SBB
  // preserve that carry directly, without a compare/branch boolean roundtrip.
  for (unsigned Op : {ISD::ADDC, ISD::ADDE, ISD::SUBC, ISD::SUBE})
    setOperationAction(Op, MVT::i16, Legal);
  // Constant division may request only the high product word. Selection
  // already supports the native 8086 full DX:AX product via *_MUL_LOHI.
  setOperationAction(ISD::MULHU, MVT::i16, Expand);
  setOperationAction(ISD::MULHS, MVT::i16, Expand);
  setOperationAction(ISD::DYNAMIC_STACKALLOC, MVT::i16, Expand);
  setOperationAction(ISD::STACKSAVE, MVT::Other, Expand);
  setOperationAction(ISD::STACKRESTORE, MVT::Other, Expand);
  setOperationAction(ISD::GlobalAddress, MVT::i32, Custom);
  setOperationAction(ISD::ADDRSPACECAST, MVT::i16, Custom);
  setOperationAction(ISD::ADDRSPACECAST, MVT::i32, Custom);
  setOperationAction(ISD::LOAD, MVT::i32, Custom);
  setOperationAction(ISD::STORE, MVT::i32, Custom);
  setTargetDAGCombine(ISD::MUL);
  setTargetDAGCombine(ISD::LOAD);
  setTargetDAGCombine(ISD::STORE);
  setOperationAction(ISD::VASTART, MVT::Other, Custom);
  // In far-data models the va_list object contains an i32 pointer.  Have the
  // type legalizer invoke the custom VASTART lowering before it tries to
  // expand that pointer operand as an ordinary integer.
  setOperationAction(ISD::VASTART, MVT::i32, Custom);
  setOperationAction(ISD::VAARG, MVT::Other, Expand);
  setOperationAction(ISD::VAEND, MVT::Other, Expand);
  setOperationAction(ISD::VACOPY, MVT::Other, Expand);
  setOperationAction(ISD::VAEND, MVT::i32, Custom);
  setOperationAction(ISD::VACOPY, MVT::i32, Custom);

  // The 8086 and 8088 raise divide error when signed IDIV would produce the
  // representable quotient INT16_MIN. Route signed word division through
  // compiler-rt on those CPUs; the helper guards that case before using IDIV.
  // The 80186 and later implement the full signed 16-bit quotient range.
  if (STI.is8086()) {
    setOperationAction(ISD::SDIV, MVT::i16, LibCall);
    setOperationAction(ISD::SREM, MVT::i16, LibCall);
    setOperationAction(ISD::SDIVREM, MVT::i16, Expand);
  }

  // These will become compiler-rt libcalls.  Keeping them explicitly out of
  // the legal set prevents accidental selection of post-286 instructions.
  for (MVT VT : {MVT::i8, MVT::i16}) {
    setOperationAction(ISD::CTPOP, VT, Expand);
    setOperationAction(ISD::CTLZ, VT, Expand);
    setOperationAction(ISD::CTTZ, VT, Expand);
  }
}

const char *IA16TargetLowering::getTargetNodeName(unsigned Opcode) const {
  switch (Opcode) {
  case IA16ISD::RET_GLUE:
    return "IA16ISD::RET_GLUE";
  default:
    return nullptr;
  }
}

static bool isIA16StackAddress(SDValue Ptr) {
  if (isa<FrameIndexSDNode>(Ptr))
    return true;
  return (Ptr.getOpcode() == ISD::ADD || Ptr.getOpcode() == ISD::OR) &&
         isa<ConstantSDNode>(Ptr.getOperand(1)) &&
         isIA16StackAddress(Ptr.getOperand(0));
}

static bool isIA16LinearHuge(SelectionDAG &DAG) {
  return isIA16ProtectedHuge(
      *DAG.getMachineFunction().getFunction().getParent());
}

static bool isIA16ProtectedMode(SelectionDAG &DAG) {
  const auto *Mode = mdconst::extract_or_null<ConstantInt>(
      DAG.getMachineFunction().getFunction().getParent()->getModuleFlag(
          "ia16-protected-mode"));
  return Mode && !Mode->isZero();
}

uint32_t IA16TargetLowering::getWordMultiplyShift(const IA16Subtarget &ST,
                                                  const Function &F,
                                                  const APInt &Coefficient) {
  assert(Coefficient.getBitWidth() == 16 && "expected a word multiplier");
  if (!ST.is8086() || ST.getTuneCPUKind() != IA16::CPUKind::I8088 ||
      F.hasOptSize() || F.hasOptNone() ||
      ST.getTargetLowering()->getTargetMachine().getOptLevel() ==
          CodeGenOptLevel::None)
    return 0;

  // These coefficients improve the measured 8088 execution time. Retain the
  // ordinary multiply for size objectives and other tuning models.
  switch (Coefficient.getSExtValue()) {
  case 5:
  case -5:
    return 2;
  case 9:
  case -9:
    return 3;
  case 33:
  case -33:
    return 5;
  default:
    return 0;
  }
}

// Use the generic shift/add identity, with access to the function's objective.
// Run after legalization so a full multiply with a live high half can be
// reused by the generic combine first.
static SDValue combineWordMultiply(SDNode *N, SelectionDAG &DAG) {
  if (N->getValueType(0) != MVT::i16)
    return SDValue();
  const auto *C = dyn_cast<ConstantSDNode>(N->getOperand(1));
  if (!C || C->isOpaque())
    return SDValue();

  const MachineFunction &MF = DAG.getMachineFunction();
  const APInt &Coefficient = C->getAPIntValue();
  const uint32_t Shift = IA16TargetLowering::getWordMultiplyShift(
      MF.getSubtarget<IA16Subtarget>(), MF.getFunction(), Coefficient);
  if (!Shift)
    return SDValue();

  // Both uses must see the same value. The intermediate shift and addition
  // are modular even when the original multiplication has a no-wrap flag.
  const SDLoc DL(N);
  SDValue X = DAG.getFreeze(N->getOperand(0));
  SDValue Scaled = DAG.getNode(ISD::SHL, DL, MVT::i16, X,
                               DAG.getShiftAmountConstant(Shift, MVT::i16, DL));
  SDValue Product = DAG.getNode(ISD::ADD, DL, MVT::i16, Scaled, X);
  return Coefficient.isNegative() ? DAG.getNegative(Product, DL, MVT::i16)
                                  : Product;
}

// A stack slot remains SS-relative when Clang presents it through a model's
// default data address space. Keep direct accesses in the native stack address
// space, without materializing a far pointer just to dereference it again.
SDValue IA16TargetLowering::PerformDAGCombine(SDNode *N,
                                              DAGCombinerInfo &DCI) const {
  if (N->getOpcode() == ISD::MUL)
    return DCI.isAfterLegalizeDAG() ? combineWordMultiply(N, DCI.DAG)
                                    : SDValue();
  if (!DCI.isBeforeLegalize())
    return SDValue();
  auto *Mem = dyn_cast<MemSDNode>(N);
  if (!Mem || (N->getOpcode() != ISD::LOAD && N->getOpcode() != ISD::STORE))
    return SDValue();
  if ((isa<LoadSDNode>(N) && !cast<LoadSDNode>(N)->isUnindexed()) ||
      (isa<StoreSDNode>(N) && !cast<StoreSDNode>(N)->isUnindexed()))
    return SDValue();
  unsigned PtrOp = N->getOpcode() == ISD::LOAD ? 1 : 2;
  SDValue Ptr = N->getOperand(PtrOp);
  auto *Cast = dyn_cast<AddrSpaceCastSDNode>(Ptr);
  if (!Cast ||
      (Cast->getSrcAddressSpace() != 0 && Cast->getSrcAddressSpace() != 3) ||
      (Cast->getDestAddressSpace() != 1 && Cast->getDestAddressSpace() != 2) ||
      !isIA16StackAddress(Cast->getOperand(0)) ||
      (Cast->getDestAddressSpace() == 2 && isIA16ProtectedMode(DCI.DAG) &&
       !isIA16LinearHuge(DCI.DAG)))
    return SDValue();
  // Preserve SS explicitly in the memory operand after narrowing. Subsequent
  // combines can select between stack addresses or put an address in a general
  // register, where the instruction's implicit segment would otherwise be DS.
  SelectionDAG &DAG = DCI.DAG;
  MachineMemOperand *MMO = DAG.getMachineFunction().getMachineMemOperand(
      Mem->getMemOperand(), MachinePointerInfo(3),
      Mem->getMemOperand()->getMemoryType());
  SDLoc DL(N);
  SDValue Base = Cast->getOperand(0);
  if (auto *Load = dyn_cast<LoadSDNode>(N))
    return DAG.getLoad(Load->getAddressingMode(), Load->getExtensionType(),
                       Load->getValueType(0), DL, Load->getChain(), Base,
                       DAG.getPOISON(MVT::i16), Load->getMemoryVT(), MMO);
  auto *Store = cast<StoreSDNode>(N);
  return DAG.getStore(Store->getChain(), DL, Store->getValue(), Base,
                      DAG.getPOISON(MVT::i16), Store->getMemoryVT(), MMO,
                      Store->getAddressingMode(), Store->isTruncatingStore());
}

static SDValue lowerIA16AddrSpaceCast(SDValue Op, SelectionDAG &DAG) {
  auto *Cast = cast<AddrSpaceCastSDNode>(Op);
  unsigned Src = Cast->getSrcAddressSpace(), Dst = Cast->getDestAddressSpace();
  SDLoc DL(Op);
  SDValue Ptr = Op.getOperand(0);
  if (Src > 5 || Dst > 5)
    report_fatal_error("unsupported IA-16 address space conversion");
  if (isIA16LinearHuge(DAG) && ((Src >= 4) != (Dst >= 4)))
    report_fatal_error(
        "IA-16 protected huge code/data conversion is unsupported");
  if ((Src == 2 || Dst == 2) && isIA16LinearHuge(DAG)) {
    if (Src >= 4 || Dst >= 4)
      report_fatal_error(
          "IA-16 protected huge code/data conversion is unsupported");
    auto Constant = [&](uint32_t V) {
      return DAG.getConstant(V, DL, MVT::i32);
    };
    auto Shift = [&](unsigned Opcode, SDValue V, uint8_t N) {
      return DAG.getNode(Opcode, DL, MVT::i32, V,
                         DAG.getConstant(N, DL, MVT::i8));
    };
    SDValue Bits = DAG.getZExtOrTrunc(Ptr, DL, MVT::i32);
    SDValue Result;
    if (Src == 1) {
      SDValue Selector = Shift(ISD::SRL, Bits, 16);
      Result = DAG.getNode(
          ISD::ADD, DL, MVT::i32, Shift(ISD::SHL, Selector, 12),
          DAG.getNode(ISD::AND, DL, MVT::i32, Bits, Constant(0xffff)));
    } else if (Dst == 1) {
      Result = DAG.getNode(
          ISD::OR, DL, MVT::i32,
          Shift(ISD::SHL,
                DAG.getNode(ISD::AND, DL, MVT::i32, Bits, Constant(0xffff0000)),
                4),
          DAG.getNode(ISD::AND, DL, MVT::i32, Bits, Constant(0xffff)));
    } else {
      unsigned NearAS = Src == 2 ? Dst : Src;
      unsigned Reg = NearAS == 3 || (Src != 2 && isIA16StackAddress(Ptr))
                         ? X86::SS
                         : X86::DS;
      SDValue Segment(DAG.getMachineNode(X86::MOV16rs, DL, MVT::i16,
                                         DAG.getRegister(Reg, MVT::i16)),
                      0);
      SDValue Base =
          Shift(ISD::SHL, DAG.getZExtOrTrunc(Segment, DL, MVT::i32), 12);
      Result =
          DAG.getNode(Src == 2 ? ISD::SUB : ISD::ADD, DL, MVT::i32, Bits, Base);
      Result = DAG.getSelectCC(DL, Bits, Constant(0), Constant(0), Result,
                               ISD::SETEQ);
    }
    return DAG.getZExtOrTrunc(Result, DL, Op.getValueType());
  }
  if ((Src == 2 || Dst == 2) && isIA16ProtectedMode(DAG))
    report_fatal_error(
        "IA-16 huge pointer conversion is unsupported in protected mode");
  if (Ptr.getValueType() == MVT::i16 && Op.getValueType() == MVT::i16)
    return Ptr;
  if (Op.getValueType() == MVT::i16 && Src == 2) {
    // Normalization changes the paragraph even for a pointer originating in
    // DS/SS/CS. Recover the implicit-segment-relative offset, not its low
    // nibble. Out-of-segment conversions retain the ABI's undefined behavior.
    unsigned Reg = Dst == 3 ? X86::SS : Dst == 4 ? X86::CS : X86::DS;
    SDValue Base = SDValue(DAG.getMachineNode(X86::MOV16rs, DL, MVT::i16,
                                              DAG.getRegister(Reg, MVT::i16)),
                           0);
    SDValue Segment =
        DAG.getNode(ISD::TRUNCATE, DL, MVT::i16,
                    DAG.getNode(ISD::SRL, DL, MVT::i32, Ptr,
                                DAG.getConstant(16, DL, MVT::i8)));
    SDValue Offset = DAG.getNode(ISD::TRUNCATE, DL, MVT::i16, Ptr);
    SDValue Delta = DAG.getNode(ISD::SUB, DL, MVT::i16, Segment, Base);
    SDValue Relative =
        DAG.getNode(ISD::ADD, DL, MVT::i16, Offset,
                    DAG.getNode(ISD::SHL, DL, MVT::i16, Delta,
                                DAG.getConstant(4, DL, MVT::i8)));
    return DAG.getSelectCC(DL, Ptr, DAG.getConstant(0, DL, MVT::i32),
                           DAG.getConstant(0, DL, MVT::i16), Relative,
                           ISD::SETEQ);
  }
  if (Op.getValueType() == MVT::i16)
    return DAG.getNode(ISD::TRUNCATE, DL, MVT::i16, Ptr);

  SDValue Offset, Segment;
  if (Ptr.getValueType() == MVT::i16) {
    Offset = Ptr;
    unsigned Reg = Src == 3 || isIA16StackAddress(Ptr) ? X86::SS
                   : Src == 4                          ? X86::CS
                                                       : X86::DS;
    Segment = SDValue(DAG.getMachineNode(X86::MOV16rs, DL, MVT::i16,
                                         DAG.getRegister(Reg, MVT::i16)),
                      0);
    // Every address space uses all-zero null. Do not attach DS/SS/CS to it.
    Segment =
        DAG.getSelectCC(DL, Offset, DAG.getConstant(0, DL, MVT::i16),
                        DAG.getConstant(0, DL, MVT::i16), Segment, ISD::SETEQ);
  } else {
    if (Dst != 2)
      return Ptr;
    Offset = DAG.getNode(ISD::TRUNCATE, DL, MVT::i16, Ptr);
    Segment = DAG.getNode(ISD::TRUNCATE, DL, MVT::i16,
                          DAG.getNode(ISD::SRL, DL, MVT::i32, Ptr,
                                      DAG.getConstant(16, DL, MVT::i8)));
  }
  if (Dst == 2) {
    Segment = DAG.getNode(ISD::ADD, DL, MVT::i16, Segment,
                          DAG.getNode(ISD::SRL, DL, MVT::i16, Offset,
                                      DAG.getConstant(4, DL, MVT::i8)));
    Offset = DAG.getNode(ISD::AND, DL, MVT::i16, Offset,
                         DAG.getConstant(15, DL, MVT::i16));
  }
  return DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i32, Offset, Segment);
}

SDValue IA16TargetLowering::LowerOperation(SDValue Op,
                                           SelectionDAG &DAG) const {
  if (Op.getOpcode() == ISD::ADDRSPACECAST)
    return lowerIA16AddrSpaceCast(Op, DAG);
  if (Op.getOpcode() == ISD::VAEND)
    return Op.getOperand(0);
  if (Op.getOpcode() == ISD::VACOPY) {
    SDLoc DL(Op);
    const Value *DstValue = cast<SrcValueSDNode>(Op.getOperand(3))->getValue();
    const Value *SrcValue = cast<SrcValueSDNode>(Op.getOperand(4))->getValue();
    SDValue Load = DAG.getLoad(MVT::i32, DL, Op.getOperand(0), Op.getOperand(2),
                               MachinePointerInfo(SrcValue), Align(2));
    return DAG.getStore(Load.getValue(1), DL, Load, Op.getOperand(1),
                        MachinePointerInfo(DstValue), Align(2));
  }
  if (Op.getOpcode() != ISD::VASTART)
    report_fatal_error("unexpected custom IA-16 DAG operation");

  MachineFunction &MF = DAG.getMachineFunction();
  const auto *FuncInfo = MF.getInfo<IA16MachineFunctionInfo>();
  SDLoc DL(Op);
  SDValue FrameIndex =
      DAG.getFrameIndex(FuncInfo->getVarArgsFrameIndex(), MVT::i16);
  SDValue StoredValue = FrameIndex;
  if (isIA16LinearHuge(DAG) || Op.getOperand(1).getValueType() == MVT::i32) {
    SDValue StackSegment =
        SDValue(DAG.getMachineNode(X86::MOV16rs, DL, MVT::i16,
                                   DAG.getRegister(X86::SS, MVT::i16)),
                0);
    const Module &M = *MF.getFunction().getParent();
    auto *Model =
        dyn_cast_or_null<MDString>(M.getModuleFlag("ia16-memory-model"));
    SDValue Offset = FrameIndex;
    StringRef ABI = DAG.getTarget().getTargetABIName(M);
    if (ABI == "huge-pm") {
      // SS is canonical (a multiple of16), so its logical base has a
      // zero low word. Keep both stores legal even for a near cursor object.
      SDValue High = DAG.getNode(ISD::SRL, DL, MVT::i16, StackSegment,
                                 DAG.getConstant(4, DL, MVT::i8));
      const Value *Dst = cast<SrcValueSDNode>(Op.getOperand(2))->getValue();
      MachinePointerInfo Info(Dst);
      SDValue LowStore = DAG.getStore(Op.getOperand(0), DL, Offset,
                                      Op.getOperand(1), Info, Align(2));
      SDValue NextWord =
          DAG.getMemBasePlusOffset(Op.getOperand(1), TypeSize::getFixed(2), DL);
      return DAG.getStore(LowStore, DL, High, NextWord, Info.getWithOffset(2),
                          Align(2));
    }
    if (ABI == "huge" ||
        (ABI.empty() && Model && Model->getString() == "huge")) {
      if (isIA16ProtectedMode(DAG))
        report_fatal_error(
            "IA-16 huge va_start is unsupported in protected mode");
      StackSegment = DAG.getNode(ISD::ADD, DL, MVT::i16, StackSegment,
                                 DAG.getNode(ISD::SRL, DL, MVT::i16, Offset,
                                             DAG.getConstant(4, DL, MVT::i8)));
      Offset = DAG.getNode(ISD::AND, DL, MVT::i16, Offset,
                           DAG.getConstant(15, DL, MVT::i16));
    }
    StoredValue =
        DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i32, Offset, StackSegment);
  }
  const Value *SrcValue = cast<SrcValueSDNode>(Op.getOperand(2))->getValue();
  return DAG.getStore(Op.getOperand(0), DL, StoredValue, Op.getOperand(1),
                      MachinePointerInfo(SrcValue), Align(2));
}

// Split the address before the generic type legalizer tries to expand it as
// an ordinary integer operand. Each pseudo preserves ES around one access;
// keeping that sequence indivisible also prevents unrelated near accesses or
// register spills from observing a temporary segment state.
void IA16TargetLowering::LowerOperationWrapper(
    SDNode *N, SmallVectorImpl<SDValue> &Results, SelectionDAG &DAG) const {
  auto *Load = dyn_cast<LoadSDNode>(N);
  auto *Store = dyn_cast<StoreSDNode>(N);
  if (!Load && !Store) {
    TargetLowering::LowerOperationWrapper(N, Results, DAG);
    return;
  }
  SDValue Ptr = Load ? Load->getBasePtr() : Store->getBasePtr();
  unsigned AddressSpace =
      Load ? Load->getAddressSpace() : Store->getAddressSpace();
  if (AddressSpace == 2 && isIA16ProtectedMode(DAG) && !isIA16LinearHuge(DAG))
    report_fatal_error(
        "IA-16 huge memory access is unsupported in protected mode");
  EVT MemVT = Load ? Load->getMemoryVT() : Store->getMemoryVT();
  if (Ptr.getValueType() != MVT::i32 ||
      (!MemVT.isInteger() || MemVT.getSizeInBits() > 16) ||
      (Store && !isTypeLegal(Store->getValue().getValueType())))
    return;
  SDLoc DL(N);
  SDValue Offset = DAG.getNode(ISD::TRUNCATE, DL, MVT::i16, Ptr);
  bool LinearHuge = AddressSpace == 2 && isIA16LinearHuge(DAG);
  if (LinearHuge)
    Offset = DAG.getNode(ISD::AND, DL, MVT::i16, Offset,
                         DAG.getConstant(0x7fff, DL, MVT::i16));
  // Constrain the access copy, not the value's complete live range. A value
  // also used by byte arithmetic otherwise intersects the address class at BX.
  SDValue AddressRC =
      DAG.getTargetConstant(X86::IA16_ADDR16RegClassID, DL, MVT::i32);
  Offset = SDValue(DAG.getMachineNode(TargetOpcode::COPY_TO_REGCLASS, DL,
                                      MVT::i16, Offset, AddressRC),
                   0);
  SDValue Segment = DAG.getNode(ISD::TRUNCATE, DL, MVT::i16,
                                DAG.getNode(ISD::SRL, DL, MVT::i32, Ptr,
                                            DAG.getConstant(16, DL, MVT::i8)));
  if (LinearHuge) {
    SDValue Window = DAG.getNode(ISD::SRL, DL, MVT::i32, Ptr,
                                 DAG.getConstant(15, DL, MVT::i8));
    Segment = DAG.getNode(ISD::SHL, DL, MVT::i16,
                          DAG.getZExtOrTrunc(Window, DL, MVT::i16),
                          DAG.getConstant(3, DL, MVT::i8));
  }
  bool Byte = MemVT.getSizeInBits() <= 8;
  EVT AccessVT = Byte ? MVT::i8 : MVT::i16;
  MachineSDNode *Access;
  if (Load) {
    Access = DAG.getMachineNode(Byte ? X86::IA16_FARLOAD8 : X86::IA16_FARLOAD16,
                                DL, DAG.getVTList(AccessVT, MVT::Other),
                                {Offset, Segment, Load->getChain()});
    DAG.setNodeMemRefs(Access, {Load->getMemOperand()});
    SDValue Value(Access, 0);
    if (MemVT != AccessVT) {
      unsigned Bits = MemVT.getSizeInBits();
      Value = DAG.getNode(ISD::AND, DL, AccessVT, Value,
                          DAG.getConstant((1u << Bits) - 1, DL, AccessVT));
      if (Load->getExtensionType() == ISD::SEXTLOAD) {
        SDValue Sign = DAG.getConstant(1u << (Bits - 1), DL, AccessVT);
        Value =
            DAG.getNode(ISD::SUB, DL, AccessVT,
                        DAG.getNode(ISD::XOR, DL, AccessVT, Value, Sign), Sign);
      }
    }
    if (Load->getValueType(0) != AccessVT)
      Value = DAG.getNode(Load->getExtensionType() == ISD::SEXTLOAD
                              ? ISD::SIGN_EXTEND
                              : ISD::ZERO_EXTEND,
                          DL, Load->getValueType(0), Value);
    Results.append({Value, SDValue(Access, 1)});
  } else {
    SDValue Value = Store->getValue();
    if (Value.getValueType() != AccessVT)
      Value = DAG.getNode(ISD::TRUNCATE, DL, AccessVT, Value);
    if (MemVT != AccessVT)
      Value = DAG.getNode(
          ISD::AND, DL, AccessVT, Value,
          DAG.getConstant((1u << MemVT.getSizeInBits()) - 1, DL, AccessVT));
    Access = DAG.getMachineNode(
        Byte ? X86::IA16_FARSTORE8 : X86::IA16_FARSTORE16, DL, MVT::Other,
        {Offset, Segment, Value, Store->getChain()});
    DAG.setNodeMemRefs(Access, {Store->getMemOperand()});
    Results.push_back(SDValue(Access, 0));
  }
}

void IA16TargetLowering::ReplaceNodeResults(SDNode *N,
                                            SmallVectorImpl<SDValue> &Results,
                                            SelectionDAG &DAG) const {
  if (N->getOpcode() == ISD::ADDRSPACECAST) {
    Results.push_back(lowerIA16AddrSpaceCast(SDValue(N, 0), DAG));
    return;
  }
  if (N->getOpcode() == ISD::LOAD)
    return; // Let generic legalization split wide loaded values first.
  auto *GA = dyn_cast<GlobalAddressSDNode>(N);
  if (!GA || (GA->getAddressSpace() != 1 && GA->getAddressSpace() != 2 &&
              GA->getAddressSpace() != 5))
    report_fatal_error("unsupported IA-16 wide global address");
  bool Code = GA->getAddressSpace() == 5;
  bool Huge = GA->getAddressSpace() == 2;
  if (Huge && isIA16ProtectedMode(DAG) && !isIA16LinearHuge(DAG))
    report_fatal_error(
        "IA-16 huge global address is unsupported in protected mode");
  SDLoc DL(N);
  // Data relocations materialize the object's segment and low nibble. An
  // in-object displacement belongs to pointer arithmetic, not to HUGE8's
  // one-byte REL field. Keep the full huge displacement until normalization.
  SDValue Target = DAG.getTargetGlobalAddress(GA->getGlobal(), DL, MVT::i16,
                                              Code ? GA->getOffset() : 0);
  SDValue Offset(DAG.getMachineNode(Code ? X86::IA16_FAR_CODE_OFFSET
                                         : X86::IA16_DATA_OFFSET,
                                    DL, MVT::i16, Target),
                 0);
  SDValue Segment;
  if (getTargetMachine().getCodeModel() == CodeModel::Tiny)
    Segment = SDValue(DAG.getMachineNode(X86::MOV16rs, DL, MVT::i16,
                                         DAG.getRegister(X86::CS, MVT::i16)),
                      0);
  else if (Code)
    Segment = SDValue(
        DAG.getMachineNode(X86::IA16_CODE_SEGMENT, DL, MVT::i16, Target), 0);
  else
    Segment = SDValue(
        DAG.getMachineNode(X86::IA16_DATA_SEGMENT, DL, MVT::i16, Target), 0);
  if (Huge && isIA16LinearHuge(DAG)) {
    SDValue Linear =
        DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i32, Offset, Segment);
    if (GA->getOffset())
      Linear =
          DAG.getNode(ISD::ADD, DL, MVT::i32, Linear,
                      DAG.getConstant(static_cast<uint32_t>(GA->getOffset()),
                                      DL, MVT::i32));
    Results.push_back(Linear);
    return;
  }
  // Non-tiny real-mode DATA_OFFSET/HUGE8 and DATA_SEGMENT/SEG16 already
  // encode the canonical low nibble and paragraph. Only an actual displacement
  // or a tiny CS-relative offset requires further normalization.
  if (Huge && (getTargetMachine().getCodeModel() == CodeModel::Tiny ||
               GA->getOffset() != 0)) {
    // The relative byte displacement is full width. Carry whole paragraphs
    // into the segment, retaining the low nibble as the canonical offset.
    // This also handles tiny CS-relative offsets without reconstructing and
    // then splitting the segment contribution.
    SDValue Relative = DAG.getNode(
        ISD::ADD, DL, MVT::i32,
        DAG.getNode(ISD::ZERO_EXTEND, DL, MVT::i32, Offset),
        DAG.getConstant(static_cast<uint32_t>(GA->getOffset()), DL, MVT::i32));
    Segment =
        DAG.getNode(ISD::ADD, DL, MVT::i16, Segment,
                    DAG.getNode(ISD::TRUNCATE, DL, MVT::i16,
                                DAG.getNode(ISD::SRL, DL, MVT::i32, Relative,
                                            DAG.getConstant(4, DL, MVT::i8))));
    Offset = DAG.getNode(ISD::AND, DL, MVT::i16,
                         DAG.getNode(ISD::TRUNCATE, DL, MVT::i16, Relative),
                         DAG.getConstant(15, DL, MVT::i16));
  } else if (!Huge && !Code)
    Offset = DAG.getNode(
        ISD::ADD, DL, MVT::i16, Offset,
        DAG.getConstant(static_cast<uint16_t>(GA->getOffset()), DL, MVT::i16));
  Results.push_back(
      DAG.getNode(ISD::BUILD_PAIR, DL, MVT::i32, Offset, Segment));
}

MachineBasicBlock *
IA16TargetLowering::EmitInstrWithCustomInserter(MachineInstr &MI,
                                                MachineBasicBlock *MBB) const {
  bool IsSetCC = MI.getOpcode() == X86::IA16_SETCC16;
  if (!IsSetCC && MI.getOpcode() != X86::IA16_SELECTCC16)
    report_fatal_error("unexpected IA-16 custom-inserter instruction");

  MachineFunction &MF = *MBB->getParent();
  MachineRegisterInfo &MRI = MF.getRegInfo();
  const auto &TII = *MF.getSubtarget<IA16Subtarget>().getInstrInfo();
  const BasicBlock *IRBB = MBB->getBasicBlock();
  MachineFunction::iterator InsertAt = std::next(MBB->getIterator());
  MachineBasicBlock *FalseMBB = MF.CreateMachineBasicBlock(IRBB);
  MachineBasicBlock *SinkMBB = MF.CreateMachineBasicBlock(IRBB);
  MF.insert(InsertAt, FalseMBB);
  MF.insert(InsertAt, SinkMBB);

  // A select may be expanded after CALLSEQ_START while computing an outgoing
  // argument.  Preserve the active call-frame depth on blocks introduced by
  // the expansion so the verifier and later frame passes see one continuous
  // call sequence.
  unsigned CallFrameSize = TII.getCallFrameSizeAt(MI);
  FalseMBB->setCallFrameSize(CallFrameSize);
  SinkMBB->setCallFrameSize(CallFrameSize);

  SinkMBB->splice(SinkMBB->begin(), MBB, std::next(MI.getIterator()),
                  MBB->end());
  SinkMBB->transferSuccessorsAndUpdatePHIs(MBB);
  MBB->addSuccessor(FalseMBB);
  MBB->addSuccessor(SinkMBB);
  FalseMBB->addSuccessor(SinkMBB);

  const DebugLoc &DL = MI.getDebugLoc();
  Register TrueValue;
  Register FalseValue;
  unsigned CCOperand;
  if (IsSetCC) {
    TrueValue = MRI.createVirtualRegister(&X86::IA16_GR16RegClass);
    FalseValue = MRI.createVirtualRegister(&X86::IA16_GR16RegClass);
    CCOperand = 3;
    BuildMI(*MBB, MI, DL, TII.get(X86::MOV16ri), TrueValue).addImm(1);
  } else {
    TrueValue = MI.getOperand(3).getReg();
    FalseValue = MI.getOperand(4).getReg();
    CCOperand = 5;
  }
  BuildMI(*MBB, MI, DL, TII.get(X86::CMP16rr))
      .addReg(MI.getOperand(1).getReg())
      .addReg(MI.getOperand(2).getReg());
  BuildMI(*MBB, MI, DL, TII.get(X86::JCC_1))
      .addMBB(SinkMBB)
      .addImm(MI.getOperand(CCOperand).getImm());
  if (IsSetCC)
    BuildMI(*FalseMBB, FalseMBB->end(), DL, TII.get(X86::MOV16ri), FalseValue)
        .addImm(0);
  BuildMI(*SinkMBB, SinkMBB->begin(), DL, TII.get(TargetOpcode::PHI),
          MI.getOperand(0).getReg())
      .addReg(FalseValue)
      .addMBB(FalseMBB)
      .addReg(TrueValue)
      .addMBB(MBB);

  MI.eraseFromParent();
  return SinkMBB;
}

SDValue IA16TargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CallConv, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  if (!isSupportedIA16CallingConv(CallConv))
    report_fatal_error("unsupported IA-16 calling convention");
  MachineFunction &MF = DAG.getMachineFunction();
  MachineFrameInfo &MFI = MF.getFrameInfo();
  int64_t ReturnBytes = MF.getFunction().getAddressSpace() == 5 ? 4 : 2;
  int64_t Offset = ReturnBytes;
  auto Regs = argumentRegisters<ISD::InputArg>(Ins, CallConv, IsVarArg);
  for (auto [Index, Arg] : enumerate(Ins)) {
    EVT VT = Arg.VT;
    if (Arg.Flags.isByVal()) {
      if (VT != MVT::i16)
        report_fatal_error("unsupported IA-16 byval pointer type");
      unsigned Size = Arg.Flags.getByValSize();
      uint64_t RoundedSize = alignTo(uint64_t(Size), uint64_t(2));
      if (RoundedSize > 65535 - uint64_t(Offset))
        report_fatal_error("IA-16 incoming arguments exceed 65535 bytes");
      int FI = MFI.CreateFixedObject(Size, Offset, true);
      InVals.push_back(DAG.getFrameIndex(FI, MVT::i16));
      Offset += RoundedSize;
      continue;
    }
    if (VT != MVT::i8 && VT != MVT::i16)
      report_fatal_error("unsupported IA-16 argument type");

    SDValue Value;
    if (Regs[Index]) {
      Register VReg = MF.addLiveIn(Regs[Index], &X86::IA16_GR16RegClass);
      Value = DAG.getCopyFromReg(Chain, DL, VReg, MVT::i16);
      if (VT == MVT::i8)
        Value = DAG.getNode(ISD::TRUNCATE, DL, VT, Value);
    } else {
      if (Offset > 65535 - 2)
        report_fatal_error("IA-16 incoming arguments exceed 65535 bytes");
      // Sibling transfers may overwrite this caller-owned slot. Do not mark
      // its initial load invariant, and reuse the same FI for outgoing stores.
      int FI = MFI.CreateFixedObject(2, Offset, false);
      MF.getInfo<IA16MachineFunctionInfo>()->addIncomingArgumentSlot(FI);
      SDValue Addr = DAG.getFrameIndex(FI, MVT::i16);
      Value = DAG.getLoad(VT, DL, Chain, Addr,
                          MachinePointerInfo::getFixedStack(MF, FI));
      Offset += 2;
    }
    InVals.push_back(Value);
    if (Arg.Flags.isSRet()) {
      auto *FuncInfo = MF.getInfo<IA16MachineFunctionInfo>();
      if (FuncInfo->getSRetReturnReg())
        report_fatal_error("multiple IA-16 sret arguments");
      Register Reg =
          MF.getRegInfo().createVirtualRegister(getRegClassFor(MVT::i16));
      FuncInfo->setSRetReturnReg(Reg);
      SDValue Copy = DAG.getCopyToReg(DAG.getEntryNode(), DL, Reg, Value);
      Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Copy, Chain);
    }
  }
  MF.getInfo<IA16MachineFunctionInfo>()->setBytesToPop(
      calleePops(CallConv, IsVarArg) ? Offset - ReturnBytes : 0);
  MF.getInfo<IA16MachineFunctionInfo>()->setIncomingStackBytes(Offset -
                                                               ReturnBytes);
  if (IsVarArg) {
    int FI = MFI.CreateFixedObject(2, Offset, true);
    MF.getInfo<IA16MachineFunctionInfo>()->setVarArgsFrameIndex(FI);
  }
  return Chain;
}

SDValue IA16TargetLowering::LowerCall(CallLoweringInfo &CLI,
                                      SmallVectorImpl<SDValue> &InVals) const {
  if (!isSupportedIA16CallingConv(CLI.CallConv))
    report_fatal_error("unsupported IA-16 call convention");

  SelectionDAG &DAG = CLI.DAG;
  SDLoc &DL = CLI.DL;
  auto Regs =
      argumentRegisters<ISD::OutputArg>(CLI.Outs, CLI.CallConv, CLI.IsVarArg);
  uint64_t StackBytes = 0;
  for (auto [Index, Out] : enumerate(CLI.Outs)) {
    if (Regs[Index])
      continue;
    if (Out.Flags.isByVal()) {
      if (Out.VT != MVT::i16)
        report_fatal_error("unsupported IA-16 byval pointer type");
      StackBytes += alignTo(uint64_t(Out.Flags.getByValSize()), uint64_t(2));
      if (StackBytes > 65535)
        report_fatal_error("IA-16 outgoing arguments exceed 65535 bytes");
      continue;
    }
    if (Out.VT != MVT::i8 && Out.VT != MVT::i16)
      report_fatal_error("unsupported IA-16 call argument type");
    StackBytes += 2;
    if (StackBytes > 65535)
      report_fatal_error("IA-16 outgoing arguments exceed 65535 bytes");
  }
  CodeModel::Model Model = getTargetMachine().getCodeModel();
  bool FarLibcall = isa<ExternalSymbolSDNode>(CLI.Callee) &&
                    (Model == CodeModel::Medium || Model == CodeModel::Large);
  unsigned ReturnBytes =
      CLI.Callee.getValueType() == MVT::i32 || FarLibcall ? 4 : 2;
  if (StackBytes > 65535 - ReturnBytes)
    report_fatal_error("IA-16 outgoing call extent exceeds 65535 bytes");
  CLI.IsTailCall = canTailTransfer(CLI, StackBytes);
  if (CLI.CB && CLI.CB->isMustTailCall() && !CLI.IsTailCall)
    report_fatal_error("unsupported IA-16 musttail transfer");
  if (CLI.IsTailCall) {
    MachineFunction &MF = DAG.getMachineFunction();
    SDValue Chain = DAG.getStackArgumentTokenFactor(CLI.Chain);
    SmallVector<SDValue, 8> Values;
    SmallVector<SDValue, 8> Loads{Chain};
    // Evaluate every value before overwriting any potentially aliased slot.
    for (auto [Index, Out] : enumerate(CLI.Outs)) {
      SDValue Value = CLI.OutVals[Index];
      if (Out.VT == MVT::i8)
        Value = DAG.getNode(Out.Flags.isSExt() ? ISD::SIGN_EXTEND
                                               : ISD::ZERO_EXTEND,
                            DL, MVT::i16, Value);
      Register Reg =
          MF.getRegInfo().createVirtualRegister(getRegClassFor(MVT::i16));
      Chain = DAG.getCopyToReg(Chain, DL, Reg, Value);
      Values.push_back(DAG.getCopyFromReg(Chain, DL, Reg, MVT::i16));
      Loads.push_back(Values.back().getValue(1));
    }
    Chain = DAG.getNode(ISD::TokenFactor, DL, MVT::Other, Loads);
    auto Slots =
        MF.getInfo<IA16MachineFunctionInfo>()->getIncomingArgumentSlots();
    for (auto [Index, Value] : enumerate(Values)) {
      int FI = Slots[Index];
      Chain = DAG.getStore(Chain, DL, Value, DAG.getFrameIndex(FI, MVT::i16),
                           MachinePointerInfo::getFixedStack(MF, FI));
    }
    const auto *GA = cast<GlobalAddressSDNode>(CLI.Callee);
    SDValue Callee = DAG.getTargetGlobalAddress(GA->getGlobal(), DL, MVT::i16);
    MF.getFrameInfo().setHasTailCall();
    return SDValue(
        DAG.getMachineNode(X86::IA16_TCRETURN, DL, MVT::Other, {Callee, Chain}),
        0);
  }
  DAG.getMachineFunction()
      .getInfo<IA16MachineFunctionInfo>()
      ->recordOutgoingStackExtent(StackBytes + ReturnBytes);
  SDValue Chain = CLI.Chain;
  SmallVector<Register, 8> PreparedArgs;
  auto PrepareArg = [&](SDValue Value) {
    Register Reg = DAG.getMachineFunction().getRegInfo().createVirtualRegister(
        getRegClassFor(MVT::i16));
    Chain = DAG.getCopyToReg(Chain, DL, Reg, Value);
    PreparedArgs.push_back(Reg);
  };

  // Compute and preserve every argument before opening the call-frame region.
  // Custom inserters may split control flow while producing an argument (for
  // example, a legalized multiword carry). Keeping those splits outside the
  // CALLSEQ_START/END pair is required by the machine verifier.
  for (int I = static_cast<int>(CLI.Outs.size()) - 1; I >= 0; --I) {
    if (Regs[I])
      continue;
    const ISD::ArgFlagsTy &Flags = CLI.Outs[I].Flags;
    if (Flags.isByVal()) {
      unsigned Size = Flags.getByValSize();
      unsigned RoundedSize = alignTo(Size, 2u);
      SDValue Base = CLI.OutVals[I];
      for (unsigned End = RoundedSize; End != 0; End -= 2) {
        unsigned Offset = End - 2;
        SDValue Address = Base;
        if (Offset)
          Address = DAG.getNode(ISD::ADD, DL, MVT::i16, Base,
                                DAG.getConstant(Offset, DL, MVT::i16));
        MVT LoadVT = Offset + 2 <= Size ? MVT::i16 : MVT::i8;
        SDValue Load =
            DAG.getLoad(LoadVT, DL, Chain, Address, MachinePointerInfo());
        SDValue Value = Load;
        Chain = Load.getValue(1);
        if (LoadVT == MVT::i8)
          Value = DAG.getNode(ISD::ZERO_EXTEND, DL, MVT::i16, Value);
        PrepareArg(Value);
      }
      continue;
    }
    SDValue Value = CLI.OutVals[I];
    if (CLI.Outs[I].VT == MVT::i8) {
      unsigned ExtendOpcode =
          CLI.Outs[I].Flags.isSExt() ? ISD::SIGN_EXTEND : ISD::ZERO_EXTEND;
      Value = DAG.getNode(ExtendOpcode, DL, MVT::i16, Value);
    }
    PrepareArg(Value);
  }

  // An 8086 indirect far call reads a four-byte pointer from memory.
  // Materialize it before the outgoing frame; BP addressing remains stable
  // across pushes.
  SDValue Callee = CLI.Callee;
  bool FarCall = Callee.getValueType() == MVT::i32 || FarLibcall;
  bool Direct =
      isa<GlobalAddressSDNode>(Callee) || isa<ExternalSymbolSDNode>(Callee);
  int FarPointerFI = 0;
  if (FarCall && !Direct) {
    FarPointerFI = DAG.getMachineFunction().getFrameInfo().CreateStackObject(
        4, Align(2), false);
    Chain = DAG.getStore(Chain, DL, Callee,
                         DAG.getFrameIndex(FarPointerFI, MVT::i16),
                         MachinePointerInfo::getFixedStack(
                             DAG.getMachineFunction(), FarPointerFI));
  }
  Chain = DAG.getCALLSEQ_START(Chain, StackBytes, 0, DL);

  // cdecl arguments are pushed right-to-left in complete 16-bit words.
  for (Register Reg : PreparedArgs) {
    SDValue Value = DAG.getCopyFromReg(Chain, DL, Reg, MVT::i16);
    Chain = Value.getValue(1);
    SDValue Ops[] = {Value, Chain};
    Chain =
        SDValue(DAG.getMachineNode(X86::IA16_PUSH16r, DL, MVT::Other, Ops), 0);
  }

  unsigned CallOpcode = X86::IA16_CALLpcrel16;
  if (auto *GA = dyn_cast<GlobalAddressSDNode>(Callee))
    Callee = DAG.getTargetGlobalAddress(GA->getGlobal(), DL, MVT::i16,
                                        GA->getOffset());
  else if (auto *ES = dyn_cast<ExternalSymbolSDNode>(Callee))
    Callee = DAG.getTargetExternalSymbol(ES->getSymbol(), MVT::i16);
  else if (!FarCall) {
    if (Callee.getValueType() != MVT::i16)
      report_fatal_error("unsupported IA-16 indirect-call pointer type");
    CallOpcode = X86::IA16_CALL16r;
  }

  // IA-16 Fast is the optimizer's internal spelling of the same near stack
  // ABI as C, including its preserved-register contract.
  const uint32_t *Mask =
      DAG.getMachineFunction()
          .getSubtarget()
          .getRegisterInfo()
          ->getCallPreservedMask(DAG.getMachineFunction(), CallingConv::C);
  SmallVector<SDValue> CallOps;
  if (FarCall && !Direct) {
    CallOpcode = X86::IA16_FARCALL16m;
    CallOps = {DAG.getTargetFrameIndex(FarPointerFI, MVT::i16),
               DAG.getTargetConstant(1, DL, MVT::i8),
               DAG.getRegister(0, MVT::i16),
               DAG.getTargetConstant(0, DL, MVT::i16),
               DAG.getRegister(X86::SS, MVT::i16)};
  } else {
    if (FarCall) {
      // Tiny has one segment and no loader relocation table. Pushing CS before
      // CALL creates exactly the architectural far-call return frame.
      if (getTargetMachine().getCodeModel() == CodeModel::Tiny)
        CallOpcode = X86::IA16_FARCALLtiny;
      else
        CallOpcode = X86::IA16_FARCALL;
    }
    CallOps.push_back(Callee);
  }
  CallOps.push_back(DAG.getRegisterMask(Mask));
  SDValue ArgGlue;
  for (auto [Index, Reg] : enumerate(Regs)) {
    if (!Reg)
      continue;
    SDValue Value = CLI.OutVals[Index];
    if (Value.getValueType() == MVT::i8)
      Value = DAG.getNode(CLI.Outs[Index].Flags.isSExt() ? ISD::SIGN_EXTEND
                                                         : ISD::ZERO_EXTEND,
                          DL, MVT::i16, Value);
    Chain = DAG.getCopyToReg(Chain, DL, Reg, Value, ArgGlue);
    ArgGlue = Chain.getValue(1);
    CallOps.push_back(DAG.getRegister(Reg, MVT::i16));
  }
  CallOps.push_back(Chain);
  if (ArgGlue)
    CallOps.push_back(ArgGlue);
  SDVTList CallVTs = DAG.getVTList(MVT::Other, MVT::Glue);
  SDNode *Call = DAG.getMachineNode(CallOpcode, DL, CallVTs, CallOps);
  Chain = SDValue(Call, 0);
  SDValue Glue(Call, 1);

  // Keep the call-frame destroy between the call and its result copies. This
  // makes even otherwise-pure legalization libcalls retain and serialize the
  // caller cleanup through the returned value dependency.
  Chain = DAG.getCALLSEQ_END(
      Chain, StackBytes,
      calleePops(CLI.CallConv, CLI.IsVarArg) ? StackBytes : 0, Glue, DL);
  Glue = Chain.getValue(1);

  for (auto [Index, In] : llvm::enumerate(CLI.Ins)) {
    if (In.VT != MVT::i8 && In.VT != MVT::i16)
      report_fatal_error("unsupported IA-16 call result type");
    if (In.VT == MVT::i8 && (Index != 0 || CLI.Ins.size() != 1))
      report_fatal_error("unsupported IA-16 multiword call result");
    if (Index > 1)
      report_fatal_error("unsupported IA-16 multiword call result");
    MCRegister ResultReg = In.VT == MVT::i8 ? X86::AL
                           : Index == 0     ? X86::AX
                                            : X86::DX;
    SDValue Result = DAG.getCopyFromReg(Chain, DL, ResultReg, In.VT, Glue);
    InVals.push_back(Result);
    Chain = Result.getValue(1);
    Glue = Result.getValue(2);
  }
  return Chain;
}

bool IA16TargetLowering::CanLowerReturn(
    CallingConv::ID CallConv, MachineFunction &, bool,
    const SmallVectorImpl<ISD::OutputArg> &Outs, LLVMContext &,
    const Type *) const {
  if (!isSupportedIA16CallingConv(CallConv) || Outs.size() > 2)
    return false;
  if (Outs.empty())
    return true;
  if (Outs.size() == 1)
    return Outs.front().VT == MVT::i8 || Outs.front().VT == MVT::i16;
  return Outs[0].VT == MVT::i16 && Outs[1].VT == MVT::i16;
}

SDValue
IA16TargetLowering::LowerReturn(SDValue Chain, CallingConv::ID CallConv, bool,
                                const SmallVectorImpl<ISD::OutputArg> &Outs,
                                const SmallVectorImpl<SDValue> &OutVals,
                                const SDLoc &DL, SelectionDAG &DAG) const {
  if (DAG.getMachineFunction().getFunction().hasFnAttribute("ia16-interrupt")) {
    if (!Outs.empty())
      report_fatal_error("IA-16 interrupt functions cannot return a value");
    return SDValue(DAG.getMachineNode(X86::IRET16, DL, MVT::Other, Chain), 0);
  }

  if (!CanLowerReturn(CallConv, DAG.getMachineFunction(), false, Outs,
                      *DAG.getContext(), nullptr))
    report_fatal_error("unsupported IA-16 return type");

  SmallVector<SDValue, 2> RetOps;
  for (auto [Index, Out] : llvm::enumerate(Outs)) {
    MVT VT = Out.VT;
    MCRegister Reg = VT == MVT::i8 ? X86::AL : Index == 0 ? X86::AX : X86::DX;
    Chain = DAG.getCopyToReg(Chain, DL, Reg, OutVals[Index]);
    RetOps.push_back(DAG.getRegister(Reg, VT));
  }

  if (Register SRetReg = DAG.getMachineFunction()
                             .getInfo<IA16MachineFunctionInfo>()
                             ->getSRetReturnReg()) {
    SDValue Value = DAG.getCopyFromReg(Chain, DL, SRetReg, MVT::i16);
    Chain = Value.getValue(1);
    Chain = DAG.getCopyToReg(Chain, DL, X86::AX, Value);
    RetOps.push_back(DAG.getRegister(X86::AX, MVT::i16));
  }
  unsigned Pop = DAG.getMachineFunction()
                     .getInfo<IA16MachineFunctionInfo>()
                     ->getBytesToPop();
  bool Far = DAG.getMachineFunction().getFunction().getAddressSpace() == 5;
  unsigned Opcode = Far ? X86::LRET16 : X86::RET16;
  if (Pop) {
    Opcode = Far ? X86::LRETI16 : X86::RETI16;
    RetOps.insert(RetOps.begin(), DAG.getTargetConstant(Pop, DL, MVT::i16));
  }
  RetOps.push_back(Chain);
  assert(Chain.getNode() && "IA-16 return chain must be valid");
  return SDValue(DAG.getMachineNode(Opcode, DL, MVT::Other, RetOps), 0);
}
