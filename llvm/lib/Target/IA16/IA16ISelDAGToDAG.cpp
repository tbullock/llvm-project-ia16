//===-- IA16ISelDAGToDAG.cpp - IA-16 DAG instruction selector -----------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16ISelLowering.h"
#include "IA16TargetMachine.h"
#include "MCTargetDesc/X86BaseInfo.h"
#include "MCTargetDesc/X86MCTargetDesc.h"
#include "llvm/CodeGen/SelectionDAGISel.h"
#include "llvm/Pass.h"
#include "llvm/Support/Debug.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

#define DEBUG_TYPE "ia16-isel"
#define PASS_NAME "IA-16 DAG Instruction Selection"

namespace {

static std::optional<X86::CondCode> getIA16CondCode(ISD::CondCode CC) {
  switch (CC) {
  case ISD::SETEQ:
    return X86::COND_E;
  case ISD::SETNE:
    return X86::COND_NE;
  case ISD::SETLT:
    return X86::COND_L;
  case ISD::SETLE:
    return X86::COND_LE;
  case ISD::SETGT:
    return X86::COND_G;
  case ISD::SETGE:
    return X86::COND_GE;
  case ISD::SETULT:
    return X86::COND_B;
  case ISD::SETULE:
    return X86::COND_BE;
  case ISD::SETUGT:
    return X86::COND_A;
  case ISD::SETUGE:
    return X86::COND_AE;
  default:
    return std::nullopt;
  }
}

class IA16DAGToDAGISel final : public SelectionDAGISel {
  SDValue zeroExtendByte(SDValue Value, const SDLoc &DL) {
    return SDValue(
        CurDAG->getMachineNode(X86::IA16_ZEXT8_16, DL, MVT::i16, Value), 0);
  }

  SDValue signExtendByte(SDValue Value, const SDLoc &DL) {
    SDValue Extended = zeroExtendByte(Value, DL);
    SDValue Bias(
        CurDAG->getMachineNode(X86::MOV16ri, DL, MVT::i16,
                               CurDAG->getTargetConstant(0x80, DL, MVT::i16)),
        0);
    SDValue Biased(
        CurDAG->getMachineNode(X86::XOR16rr, DL, MVT::i16, Extended, Bias), 0);
    return SDValue(
        CurDAG->getMachineNode(X86::SUB16rr, DL, MVT::i16, Biased, Bias), 0);
  }

  void selectAddress(const MemSDNode &Mem, const SDLoc &DL,
                     SmallVectorImpl<SDValue> &Ops) {
    SDValue Ptr = Mem.getBasePtr();
    SDValue Base;
    SDValue Disp;
    // Keep split stack-slot accesses BP-relative so their implicit segment
    // remains SS even when DS differs (compact/large/huge models).
    int64_t Offset = 0;
    SDValue AddressBase = Ptr;
    if (Ptr.getOpcode() == ISD::ADD || Ptr.getOpcode() == ISD::OR) {
      if (auto *C = dyn_cast<ConstantSDNode>(Ptr.getOperand(1));
          C &&
          (Ptr.getOpcode() == ISD::ADD ||
           CurDAG->MaskedValueIsZero(Ptr.getOperand(0), C->getAPIntValue()))) {
        SDValue Candidate = Ptr.getOperand(0);
        // A short displacement avoids materializing a separate register
        // address for each fragment of an ordinary inline copy.
        if (isa<FrameIndexSDNode>(Candidate) ||
            (Ptr.getOpcode() == ISD::ADD && Ptr.hasOneUse() &&
             Ptr.getValueType() == MVT::i16 && isInt<8>(C->getSExtValue()) &&
             OptLevel != CodeGenOptLevel::None && Mem.getAddressSpace() == 0 &&
             !Mem.isVolatile() && !Mem.isAtomic() &&
             !MF->getSubtarget<IA16Subtarget>().isProtectedMode())) {
          AddressBase = Candidate;
          Offset = C->getSExtValue();
        }
      }
    }
    if (auto *FI = dyn_cast<FrameIndexSDNode>(AddressBase)) {
      Base = CurDAG->getTargetFrameIndex(FI->getIndex(), MVT::i16);
      Disp = CurDAG->getSignedTargetConstant(Offset, DL, MVT::i32);
    } else if (auto *GA = dyn_cast<GlobalAddressSDNode>(Ptr)) {
      Base = CurDAG->getRegister(0, MVT::i16);
      Disp = CurDAG->getTargetGlobalAddress(GA->getGlobal(), DL, MVT::i16,
                                            GA->getOffset());
    } else {
      SDValue RC =
          CurDAG->getTargetConstant(X86::IA16_ADDR16RegClassID, DL, MVT::i32);
      Base = SDValue(CurDAG->getMachineNode(TargetOpcode::COPY_TO_REGCLASS, DL,
                                            MVT::i16, AddressBase, RC),
                     0);
      Disp = CurDAG->getSignedTargetConstant(Offset, DL, MVT::i32);
    }
    Ops.push_back(Base);
    Ops.push_back(CurDAG->getTargetConstant(1, DL, MVT::i8));
    Ops.push_back(CurDAG->getRegister(0, MVT::i16));
    Ops.push_back(Disp);
    Ops.push_back(CurDAG->getRegister(0, MVT::i16));
  }

public:
  IA16DAGToDAGISel(IA16TargetMachine &TM, CodeGenOptLevel OptLevel)
      : SelectionDAGISel(TM, OptLevel) {}

  void Select(SDNode *N) override {
    if (N->isMachineOpcode()) {
      N->setNodeId(-1);
      return;
    }

    SDLoc DL(N);
    switch (N->getOpcode()) {
    case ISD::DEBUGTRAP:
      CurDAG->SelectNodeTo(N, X86::INT3, MVT::Other, N->getOperand(0));
      return;
    case ISD::INLINEASM:
    case ISD::INLINEASM_BR: {
      std::vector<SDValue> Ops(N->op_begin(), N->op_end());
      SelectInlineAsmMemoryOperands(Ops, DL);
      const EVT VTs[] = {MVT::Other, MVT::Glue};
      SDValue New = CurDAG->getNode(N->getOpcode(), DL, VTs, Ops);
      New->setNodeId(-1);
      ReplaceUses(N, New.getNode());
      CurDAG->RemoveDeadNode(N);
      return;
    }
    case ISD::EntryToken:
    case ISD::BasicBlock:
    case ISD::Register:
    case ISD::RegisterMask:
    case ISD::MDNODE_SDNODE:
    case ISD::TargetConstant:
    case ISD::TargetGlobalAddress:
    case ISD::TargetExternalSymbol:
    case ISD::CopyToReg:
    case ISD::CopyFromReg:
    case ISD::TokenFactor:
      N->setNodeId(-1);
      return;
    case ISD::LIFETIME_START:
    case ISD::LIFETIME_END:
      // Lifetime markers are optimization hints. Dropping them avoids turning
      // their frame-index operand into an address-producing LEA.
      ReplaceUses(SDValue(N, 0), N->getOperand(0));
      CurDAG->RemoveDeadNode(N);
      return;
    case ISD::CALLSEQ_START: {
      SDValue Ops[] = {N->getOperand(1), N->getOperand(2), N->getOperand(0)};
      CurDAG->SelectNodeTo(N, X86::IA16_ADJCALLSTACKDOWN, N->getVTList(), Ops);
      return;
    }
    case ISD::CALLSEQ_END: {
      SmallVector<SDValue, 4> Ops = {N->getOperand(1), N->getOperand(2),
                                     N->getOperand(0)};
      if (N->getNumOperands() == 4)
        Ops.push_back(N->getOperand(3));
      CurDAG->SelectNodeTo(N, X86::IA16_ADJCALLSTACKUP, N->getVTList(), Ops);
      return;
    }
    case ISD::AssertSext:
    case ISD::AssertZext:
    case ISD::AssertNoFPClass:
    case ISD::AssertAlign:
      ReplaceUses(SDValue(N, 0), N->getOperand(0));
      CurDAG->RemoveDeadNode(N);
      return;
    case ISD::FREEZE:
      CurDAG->SelectNodeTo(N, TargetOpcode::COPY, N->getValueType(0),
                           N->getOperand(0));
      return;
    case ISD::UNDEF:
    case ISD::POISON:
      if (N->getValueType(0) == MVT::i8 || N->getValueType(0) == MVT::i16) {
        CurDAG->SelectNodeTo(N, TargetOpcode::IMPLICIT_DEF, N->getValueType(0));
        return;
      }
      break;
    case ISD::TargetFrameIndex:
      N->setNodeId(-1);
      return;
    case ISD::FrameIndex: {
      auto *FI = cast<FrameIndexSDNode>(N);
      SDValue Ops[] = {CurDAG->getTargetFrameIndex(FI->getIndex(), MVT::i16),
                       CurDAG->getTargetConstant(1, DL, MVT::i8),
                       CurDAG->getRegister(0, MVT::i16),
                       CurDAG->getSignedTargetConstant(0, DL, MVT::i32),
                       CurDAG->getRegister(0, MVT::i16)};
      CurDAG->SelectNodeTo(N, X86::LEA16r, MVT::i16, Ops);
      return;
    }
    case ISD::GlobalAddress: {
      auto *GA = cast<GlobalAddressSDNode>(N);
      SDValue Address = CurDAG->getTargetGlobalAddress(
          GA->getGlobal(), DL, MVT::i16, GA->getOffset());
      CurDAG->SelectNodeTo(
          N, GA->getAddressSpace() == 4 ? X86::IA16_CODE_OFFSET : X86::MOV16ri,
          MVT::i16, Address);
      return;
    }
    case ISD::Constant: {
      auto *C = cast<ConstantSDNode>(N);
      EVT VT = N->getValueType(0);
      if (VT == MVT::i16) {
        SDValue Imm = CurDAG->getTargetConstant(C->getAPIntValue(), DL, VT);
        CurDAG->SelectNodeTo(N, X86::MOV16ri, MVT::i16, Imm);
        return;
      }
      if (VT == MVT::i8) {
        SDValue Imm = CurDAG->getTargetConstant(C->getAPIntValue(), DL, VT);
        CurDAG->SelectNodeTo(N, X86::MOV8ri, MVT::i8, Imm);
        return;
      }
      break;
    }
    case ISD::TRUNCATE:
      if (N->getValueType(0) == MVT::i8 &&
          N->getOperand(0).getValueType() == MVT::i16) {
        // Keep the byte-addressable source constraint on a real target
        // instruction through coalescing and register allocation. A generic
        // extract-subregister copy can otherwise acquire SI/DI aliases.
        CurDAG->SelectNodeTo(N, X86::IA16_TRUNC16_8, MVT::i8, N->getOperand(0));
        return;
      }
      break;
    case ISD::ANY_EXTEND:
    case ISD::ZERO_EXTEND:
      if (N->getValueType(0) == MVT::i16 &&
          N->getOperand(0).getValueType() == MVT::i8) {
        ReplaceNode(N, zeroExtendByte(N->getOperand(0), DL).getNode());
        return;
      }
      break;
    case ISD::SIGN_EXTEND:
      if (N->getValueType(0) == MVT::i16 &&
          N->getOperand(0).getValueType() == MVT::i8) {
        ReplaceNode(N, signExtendByte(N->getOperand(0), DL).getNode());
        return;
      }
      break;
    case ISD::SETCC: {
      if (N->getValueType(0) != MVT::i16 ||
          N->getOperand(0).getValueType() != N->getOperand(1).getValueType())
        break;
      auto *CCNode = cast<CondCodeSDNode>(N->getOperand(2));
      std::optional<X86::CondCode> CC = getIA16CondCode(CCNode->get());
      if (!CC)
        break;
      SDValue LHS = N->getOperand(0);
      SDValue RHS = N->getOperand(1);
      if (LHS.getValueType() == MVT::i8) {
        bool IsSigned =
            CCNode->get() == ISD::SETLT || CCNode->get() == ISD::SETLE ||
            CCNode->get() == ISD::SETGT || CCNode->get() == ISD::SETGE;
        LHS = IsSigned ? signExtendByte(LHS, DL) : zeroExtendByte(LHS, DL);
        RHS = IsSigned ? signExtendByte(RHS, DL) : zeroExtendByte(RHS, DL);
      } else if (LHS.getValueType() != MVT::i16) {
        break;
      }
      SDValue Ops[] = {LHS, RHS, CurDAG->getTargetConstant(*CC, DL, MVT::i8)};
      CurDAG->SelectNodeTo(N, X86::IA16_SETCC16, MVT::i16, Ops);
      return;
    }
    case ISD::SELECT_CC: {
      if (N->getValueType(0) != MVT::i16 ||
          N->getOperand(0).getValueType() != N->getOperand(1).getValueType() ||
          N->getOperand(2).getValueType() != MVT::i16 ||
          N->getOperand(3).getValueType() != MVT::i16)
        break;
      auto *CCNode = cast<CondCodeSDNode>(N->getOperand(4));
      std::optional<X86::CondCode> CC = getIA16CondCode(CCNode->get());
      if (!CC)
        break;
      SDValue LHS = N->getOperand(0);
      SDValue RHS = N->getOperand(1);
      if (LHS.getValueType() == MVT::i8) {
        bool IsSigned =
            CCNode->get() == ISD::SETLT || CCNode->get() == ISD::SETLE ||
            CCNode->get() == ISD::SETGT || CCNode->get() == ISD::SETGE;
        LHS = IsSigned ? signExtendByte(LHS, DL) : zeroExtendByte(LHS, DL);
        RHS = IsSigned ? signExtendByte(RHS, DL) : zeroExtendByte(RHS, DL);
      } else if (LHS.getValueType() != MVT::i16) {
        break;
      }
      SDValue Ops[] = {LHS, RHS, N->getOperand(2), N->getOperand(3),
                       CurDAG->getTargetConstant(*CC, DL, MVT::i8)};
      CurDAG->SelectNodeTo(N, X86::IA16_SELECTCC16, MVT::i16, Ops);
      return;
    }
    case ISD::ADDC:
    case ISD::ADDE:
    case ISD::SUBC:
    case ISD::SUBE:
      if (N->getValueType(0) == MVT::i16) {
        bool Sub = N->getOpcode() == ISD::SUBC || N->getOpcode() == ISD::SUBE;
        bool CarryIn =
            N->getOpcode() == ISD::ADDE || N->getOpcode() == ISD::SUBE;
        unsigned Opc = Sub ? (CarryIn ? X86::SBB16rr : X86::SUB16rr)
                           : (CarryIn ? X86::ADC16rr : X86::ADD16rr);
        SmallVector<SDValue, 3> Ops = {N->getOperand(0), N->getOperand(1)};
        if (CarryIn)
          Ops.push_back(N->getOperand(2)); // Flags glue from the low word.
        CurDAG->SelectNodeTo(N, Opc, N->getVTList(), Ops);
        return;
      }
      break;
    case ISD::ADD:
    case ISD::SUB:
    case ISD::AND:
    case ISD::OR:
    case ISD::XOR:
      if (N->getValueType(0) == MVT::i8 || N->getValueType(0) == MVT::i16) {
        bool IsByte = N->getValueType(0) == MVT::i8;
        unsigned Opc = 0;
        switch (N->getOpcode()) {
        case ISD::ADD:
          Opc = IsByte ? X86::ADD8rr : X86::ADD16rr;
          break;
        case ISD::SUB:
          Opc = IsByte ? X86::SUB8rr : X86::SUB16rr;
          break;
        case ISD::AND:
          Opc = IsByte ? X86::AND8rr : X86::AND16rr;
          break;
        case ISD::OR:
          Opc = IsByte ? X86::OR8rr : X86::OR16rr;
          break;
        case ISD::XOR:
          Opc = IsByte ? X86::XOR8rr : X86::XOR16rr;
          break;
        default:
          llvm_unreachable("handled IA-16 arithmetic opcode");
        }
        CurDAG->SelectNodeTo(N, Opc, N->getValueType(0), N->getOperand(0),
                             N->getOperand(1));
        return;
      }
      break;
    case ISD::MUL:
      if (N->getValueType(0) == MVT::i16) {
        SDValue InGlue = CurDAG
                             ->getCopyToReg(CurDAG->getEntryNode(), DL, X86::AX,
                                            N->getOperand(0), SDValue())
                             .getValue(1);
        SDVTList VTs = CurDAG->getVTList(MVT::i16, MVT::i16, MVT::i32);
        MachineSDNode *Mul = CurDAG->getMachineNode(X86::MUL16r, DL, VTs,
                                                    {N->getOperand(1), InGlue});
        ReplaceUses(SDValue(N, 0), SDValue(Mul, 0));
        CurDAG->RemoveDeadNode(N);
        return;
      }
      break;
    case ISD::BSWAP:
      if (N->getValueType(0) == MVT::i16) {
        CurDAG->SelectNodeTo(N, X86::IA16_BSWAP16, MVT::i16, N->getOperand(0));
        return;
      }
      break;
    case ISD::SMUL_LOHI:
    case ISD::UMUL_LOHI:
      if (N->getValueType(0) == MVT::i16 && N->getValueType(1) == MVT::i16) {
        SDValue InGlue = CurDAG
                             ->getCopyToReg(CurDAG->getEntryNode(), DL, X86::AX,
                                            N->getOperand(0), SDValue())
                             .getValue(1);
        SDVTList VTs = CurDAG->getVTList(MVT::i16, MVT::i16, MVT::i32);
        unsigned Opc =
            N->getOpcode() == ISD::SMUL_LOHI ? X86::IMUL16r : X86::MUL16r;
        MachineSDNode *Mul =
            CurDAG->getMachineNode(Opc, DL, VTs, {N->getOperand(1), InGlue});
        ReplaceUses(SDValue(N, 0), SDValue(Mul, 0));
        ReplaceUses(SDValue(N, 1), SDValue(Mul, 1));
        CurDAG->RemoveDeadNode(N);
        return;
      }
      break;
    case ISD::SDIV:
    case ISD::UDIV:
    case ISD::SREM:
    case ISD::UREM:
    case ISD::SDIVREM:
    case ISD::UDIVREM:
      if (N->getValueType(0) == MVT::i16) {
        bool IsSigned = N->getOpcode() == ISD::SDIV ||
                        N->getOpcode() == ISD::SREM ||
                        N->getOpcode() == ISD::SDIVREM;
        bool IsDivRem =
            N->getOpcode() == ISD::SDIVREM || N->getOpcode() == ISD::UDIVREM;
        bool WantsRemainder =
            N->getOpcode() == ISD::SREM || N->getOpcode() == ISD::UREM;

        SDValue InGlue = CurDAG
                             ->getCopyToReg(CurDAG->getEntryNode(), DL, X86::AX,
                                            N->getOperand(0), SDValue())
                             .getValue(1);
        if (IsSigned) {
          InGlue = SDValue(
              CurDAG->getMachineNode(X86::CWD, DL, MVT::Glue, InGlue), 0);
        } else {
          SDValue Zero(CurDAG->getMachineNode(
                           X86::MOV16ri, DL, MVT::i16,
                           CurDAG->getTargetConstant(0, DL, MVT::i16)),
                       0);
          InGlue = CurDAG
                       ->getCopyToReg(CurDAG->getEntryNode(), DL, X86::DX, Zero,
                                      InGlue)
                       .getValue(1);
        }

        unsigned Opcode = IsSigned ? X86::IDIV16r : X86::DIV16r;
        InGlue = SDValue(CurDAG->getMachineNode(Opcode, DL, MVT::Glue,
                                                N->getOperand(1), InGlue),
                         0);

        auto CopyResult = [&](unsigned ResultIndex, MCRegister ResultReg) {
          if (IsDivRem && SDValue(N, ResultIndex).use_empty())
            return;
          SDValue Result = CurDAG->getCopyFromReg(CurDAG->getEntryNode(), DL,
                                                  ResultReg, MVT::i16, InGlue);
          InGlue = Result.getValue(2);
          ReplaceUses(SDValue(N, ResultIndex), Result);
        };
        if (IsDivRem) {
          CopyResult(0, X86::AX);
          CopyResult(1, X86::DX);
        } else {
          CopyResult(0, WantsRemainder ? X86::DX : X86::AX);
        }
        CurDAG->RemoveDeadNode(N);
        return;
      }
      break;
    case ISD::SHL:
    case ISD::SRL:
    case ISD::SRA:
      if (N->getValueType(0) == MVT::i8 || N->getValueType(0) == MVT::i16) {
        MVT VT = N->getSimpleValueType(0);
        auto *Count = dyn_cast<ConstantSDNode>(N->getOperand(1));
        if (!Count) {
          SDValue CountCopy = CurDAG->getCopyToReg(
              CurDAG->getEntryNode(), DL, X86::CL, N->getOperand(1), SDValue());
          unsigned Opc = 0;
          if (N->getOpcode() == ISD::SHL)
            Opc = VT == MVT::i8 ? X86::SHL8rCL : X86::SHL16rCL;
          else if (N->getOpcode() == ISD::SRL)
            Opc = VT == MVT::i8 ? X86::SHR8rCL : X86::SHR16rCL;
          else
            Opc = VT == MVT::i8 ? X86::SAR8rCL : X86::SAR16rCL;
          SDValue Ops[] = {N->getOperand(0), CountCopy.getValue(1)};
          CurDAG->SelectNodeTo(N, Opc, VT, Ops);
          return;
        }
        unsigned Amount = Count->getZExtValue();
        unsigned Width = VT.getSizeInBits();
        if (Amount == 0) {
          ReplaceNode(N, N->getOperand(0).getNode());
          return;
        }
        if (Amount >= Width)
          break;
        const auto &STI = MF->getSubtarget<IA16Subtarget>();
        if (Amount > 1 && STI.is186OrLater()) {
          unsigned Opc = N->getOpcode() == ISD::SHL
                             ? (VT == MVT::i8 ? X86::SHL8ri : X86::SHL16ri)
                         : N->getOpcode() == ISD::SRL
                             ? (VT == MVT::i8 ? X86::SHR8ri : X86::SHR16ri)
                             : (VT == MVT::i8 ? X86::SAR8ri : X86::SAR16ri);
          SDValue Ops[] = {N->getOperand(0),
                           CurDAG->getTargetConstant(Amount, DL, MVT::i8)};
          CurDAG->SelectNodeTo(N, Opc, VT, Ops);
          return;
        }
        // 8086 has no immediate-count form. Four or more one-bit shifts
        // require at least eight bytes; materializing CL plus one shift takes
        // four before register pressure. Keep short counts free of CL pressure.
        if (Amount >= 4) {
          SDValue CountCopy = CurDAG->getCopyToReg(
              CurDAG->getEntryNode(), DL, X86::CL,
              CurDAG->getConstant(Amount, DL, MVT::i8), SDValue());
          unsigned Opc = N->getOpcode() == ISD::SHL
                             ? (VT == MVT::i8 ? X86::SHL8rCL : X86::SHL16rCL)
                         : N->getOpcode() == ISD::SRL
                             ? (VT == MVT::i8 ? X86::SHR8rCL : X86::SHR16rCL)
                             : (VT == MVT::i8 ? X86::SAR8rCL : X86::SAR16rCL);
          SDValue Ops[] = {N->getOperand(0), CountCopy.getValue(1)};
          CurDAG->SelectNodeTo(N, Opc, VT, Ops);
          return;
        }
        unsigned Opc = 0;
        if (N->getOpcode() == ISD::SHL)
          Opc = VT == MVT::i8 ? X86::SHL8r1 : X86::SHL16r1;
        else if (N->getOpcode() == ISD::SRL)
          Opc = VT == MVT::i8 ? X86::SHR8r1 : X86::SHR16r1;
        else
          Opc = VT == MVT::i8 ? X86::SAR8r1 : X86::SAR16r1;
        SDNode *Result = N->getOperand(0).getNode();
        SDValue Value = N->getOperand(0);
        for (unsigned I = 0; I != Amount; ++I) {
          Result = CurDAG->getMachineNode(Opc, DL, VT, Value);
          Value = SDValue(Result, 0);
        }
        ReplaceNode(N, Result);
        return;
      }
      break;
    case ISD::BR: {
      SDValue Ops[] = {N->getOperand(1), N->getOperand(0)};
      CurDAG->SelectNodeTo(N, X86::JMP_2, MVT::Other, Ops);
      return;
    }
    case ISD::BR_CC: {
      auto *CCNode = cast<CondCodeSDNode>(N->getOperand(1));
      std::optional<X86::CondCode> CC = getIA16CondCode(CCNode->get());
      if (!CC)
        break;
      SDValue LHS = N->getOperand(2);
      SDValue RHS = N->getOperand(3);
      EVT VT = LHS.getValueType();
      if ((VT != MVT::i8 && VT != MVT::i16) || RHS.getValueType() != VT)
        break;

      unsigned CmpOpcode = VT == MVT::i8 ? X86::CMP8rr : X86::CMP16rr;
      SDNode *Cmp = CurDAG->getMachineNode(CmpOpcode, DL, MVT::Glue, LHS, RHS);
      SDValue Ops[] = {N->getOperand(4),
                       CurDAG->getTargetConstant(*CC, DL, MVT::i8),
                       N->getOperand(0), SDValue(Cmp, 0)};
      CurDAG->SelectNodeTo(N, X86::JCC_1, MVT::Other, Ops);
      return;
    }
    case ISD::LOAD: {
      auto *Load = cast<LoadSDNode>(N);
      if (Load->getMemoryVT() != MVT::i8 && Load->getMemoryVT() != MVT::i16)
        break;
      SmallVector<SDValue, 6> Ops;
      selectAddress(*Load, DL, Ops);
      if (Load->getAddressSpace() == 3 && !isa<FrameIndexSDNode>(Ops[0]))
        Ops[4] = CurDAG->getRegister(X86::SS, MVT::i16);
      Ops.push_back(Load->getChain());
      unsigned Opc =
          Load->getMemoryVT() == MVT::i8 ? X86::MOV8rm : X86::MOV16rm;
      MVT VT = Load->getMemoryVT() == MVT::i8 ? MVT::i8 : MVT::i16;
      if (VT == MVT::i8 && Load->getValueType(0) == MVT::i16) {
        SDVTList VTs = CurDAG->getVTList(MVT::i8, MVT::Other);
        MachineSDNode *ByteLoad =
            CurDAG->getMachineNode(X86::MOV8rm, DL, VTs, Ops);
        CurDAG->setNodeMemRefs(ByteLoad, {Load->getMemOperand()});
        SDValue Value(ByteLoad, 0);
        SDValue Extended = Load->getExtensionType() == ISD::SEXTLOAD
                               ? signExtendByte(Value, DL)
                               : zeroExtendByte(Value, DL);
        ReplaceUses(SDValue(N, 0), Extended);
        ReplaceUses(SDValue(N, 1), SDValue(ByteLoad, 1));
        CurDAG->RemoveDeadNode(N);
        return;
      }
      MachineMemOperand *MMO = Load->getMemOperand();
      SDNode *Selected = CurDAG->SelectNodeTo(N, Opc, VT, MVT::Other, Ops);
      CurDAG->setNodeMemRefs(cast<MachineSDNode>(Selected), {MMO});
      return;
    }
    case ISD::STORE: {
      auto *Store = cast<StoreSDNode>(N);
      if (Store->getMemoryVT() != MVT::i8 && Store->getMemoryVT() != MVT::i16)
        break;
      SmallVector<SDValue, 7> Ops;
      selectAddress(*Store, DL, Ops);
      if (Store->getAddressSpace() == 3 && !isa<FrameIndexSDNode>(Ops[0]))
        Ops[4] = CurDAG->getRegister(X86::SS, MVT::i16);
      Ops.push_back(Store->getValue());
      Ops.push_back(Store->getChain());
      unsigned Opc =
          Store->getMemoryVT() == MVT::i8 ? X86::MOV8mr : X86::MOV16mr;
      MachineMemOperand *MMO = Store->getMemOperand();
      SDNode *Selected = CurDAG->SelectNodeTo(N, Opc, MVT::Other, Ops);
      CurDAG->setNodeMemRefs(cast<MachineSDNode>(Selected), {MMO});
      return;
    }
    case IA16ISD::RET_GLUE: {
      SmallVector<SDValue, 4> Ops;
      for (const SDUse &Op : N->ops())
        Ops.push_back(Op);
      CurDAG->SelectNodeTo(N, X86::RET16, MVT::Other, Ops);
      return;
    }
    default:
      break;
    }

    std::string Message;
    raw_string_ostream OS(Message);
    OS << "cannot select IA-16 node: ";
    N->print(OS, CurDAG);
    report_fatal_error(StringRef(OS.str()));
  }
};

class IA16DAGToDAGISelLegacy final : public SelectionDAGISelLegacy {
public:
  static char ID;
  IA16DAGToDAGISelLegacy(IA16TargetMachine &TM, CodeGenOptLevel OptLevel)
      : SelectionDAGISelLegacy(
            ID, std::make_unique<IA16DAGToDAGISel>(TM, OptLevel)) {}
};

} // end anonymous namespace

char IA16DAGToDAGISelLegacy::ID;

namespace llvm {
void initializeIA16DAGToDAGISelLegacyPass(PassRegistry &);
}

INITIALIZE_PASS(IA16DAGToDAGISelLegacy, DEBUG_TYPE, PASS_NAME, false, false)

FunctionPass *llvm::createIA16ISelDag(IA16TargetMachine &TM,
                                      CodeGenOptLevel OptLevel) {
  return new IA16DAGToDAGISelLegacy(TM, OptLevel);
}
