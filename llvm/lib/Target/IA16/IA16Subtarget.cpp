//===-- IA16Subtarget.cpp - IA-16 subtarget information ------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16Subtarget.h"
#include "llvm/ADT/SmallString.h"
#include "llvm/ADT/Twine.h"
#include "llvm/CodeGen/SelectionDAG.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/IA16ABI.h"
#include "llvm/IR/Module.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Target/TargetMachine.h"

using namespace llvm;

static StringRef getCPUOrDefault(StringRef CPU) {
  CPU = CPU.empty() ? IA16::getDefaultCPU() : CPU;
  if (IA16::parseCPU(CPU) == IA16::CPUKind::Invalid)
    report_fatal_error("invalid IA-16 CPU");
  return CPU;
}

static StringRef getTuneCPUOrDefault(StringRef CPU, StringRef TuneCPU) {
  if (TuneCPU.empty())
    return getCPUOrDefault(CPU);
  if (IA16::parseCPU(TuneCPU) == IA16::CPUKind::Invalid)
    report_fatal_error("invalid IA-16 tuning CPU");
  return TuneCPU;
}

static std::string getIA16Features(StringRef FS) {
  SmallString<128> Features("+16bit-mode");
  if (!FS.empty()) {
    Features += ',';
    Features += FS;
  }
  return Features.str().str();
}

IA16Subtarget::IA16Subtarget(const Triple &TT, StringRef CPU, StringRef TuneCPU,
                             StringRef FS, const TargetMachine &TM)
    : X86GenSubtargetInfo(TT, getCPUOrDefault(CPU),
                          getTuneCPUOrDefault(CPU, TuneCPU),
                          getIA16Features(FS)),
      CPUKind(IA16::parseCPU(getCPUOrDefault(CPU))), InstrInfo(*this),
      TLInfo(TM, *this), FrameLowering() {
  if (!getFeatureBits()[X86::Is16Bit] || getFeatureBits()[X86::Is32Bit] ||
      getFeatureBits()[X86::Is64Bit])
    report_fatal_error("IA-16 requires 16-bit execution mode");
  if (isProtectedMode() && !is286())
    report_fatal_error(
        "IA-16 protected mode requires an 80286 architecture CPU");
}

// One normalized real-mode helper accepts near, stack, far and huge operands
// without losing either segment. Protected mode uses descriptor-relative far
// helpers instead; converting through AS2 there remains forbidden.
static bool hasNearDefaultData(SelectionDAG &DAG) {
  const Module &M = *DAG.getMachineFunction().getFunction().getParent();
  StringRef ABI = DAG.getTarget().getTargetABIName(M);
  if (!ABI.empty())
    return ABI != "compact" && ABI != "large" && ABI != "huge" &&
           ABI != "huge-pm";
  if (auto *Model =
          dyn_cast_or_null<MDString>(M.getModuleFlag("ia16-memory-model")))
    return Model->getString() != "compact" && Model->getString() != "large" &&
           Model->getString() != "huge";
  return DAG.getTarget().getCodeModel() != CodeModel::Large;
}

static SDValue emitIA16MemoryCall(SelectionDAG &DAG, const SDLoc &DL,
                                  SDValue Chain, SDValue Dst, SDValue Src,
                                  SDValue Size, unsigned DstAS, unsigned SrcAS,
                                  StringRef Operation) {
  if (DstAS > 3 || (Operation != "memset" && SrcAS > 3))
    report_fatal_error("unsupported IA-16 memory intrinsic address space");
  const auto &TLI = DAG.getTargetLoweringInfo();
  const Module &M = *DAG.getMachineFunction().getFunction().getParent();
  const auto *Mode = mdconst::extract_or_null<ConstantInt>(
      M.getModuleFlag("ia16-protected-mode"));
  bool Protected = Mode && !Mode->isZero();
  bool LinearHuge = isIA16ProtectedHuge(M);
  if (Protected && !LinearHuge &&
      (DstAS == 2 || (Operation != "memset" && SrcAS == 2)))
    report_fatal_error(
        "IA-16 huge memory intrinsic is unsupported in protected mode");
  unsigned AS = Protected && !LinearHuge ? 1 : 2;
  auto Convert = [&](SDValue Pointer, unsigned FromAS) {
    return FromAS == AS
               ? Pointer
               : DAG.getAddrSpaceCast(DL, MVT::i32, Pointer, FromAS, AS);
  };
  auto &Ctx = *DAG.getContext();
  Type *PtrTy = PointerType::get(Ctx, AS);
  TargetLowering::ArgListTy Args;
  Args.emplace_back(Convert(Dst, DstAS), PtrTy);
  if (Operation == "memset")
    Args.emplace_back(DAG.getZExtOrTrunc(Src, DL, MVT::i16),
                      Type::getInt16Ty(Ctx));
  else
    Args.emplace_back(Convert(Src, SrcAS), PtrTy);
  Args.emplace_back(DAG.getZExtOrTrunc(Size, DL, MVT::i32),
                    Type::getInt32Ty(Ctx));
  std::string Name = (Twine("__ia16_") + Operation +
                      (Protected && !LinearHuge ? "_far" : "_huge"))
                         .str();
  CodeModel::Model Model = DAG.getTarget().getCodeModel();
  unsigned CodeAS =
      Model == CodeModel::Medium || Model == CodeModel::Large ? 5 : 4;
  TargetLowering::CallLoweringInfo CLI(DAG);
  CLI.setDebugLoc(DL).setChain(Chain).setCallee(
      CallingConv::C, Type::getVoidTy(Ctx),
      DAG.getExternalSymbol(
          DAG.getMachineFunction().createExternalSymbolName(Name),
          TLI.getPointerTy(DAG.getDataLayout(), CodeAS)),
      std::move(Args));
  return TLI.LowerCallTo(CLI).second;
}

SDValue IA16SelectionDAGInfo::EmitTargetCodeForMemcpy(
    SelectionDAG &DAG, const SDLoc &DL, SDValue Chain, SDValue Dst, SDValue Src,
    SDValue Size, Align DstAlign, Align SrcAlign, bool IsVolatile,
    bool AlwaysInline, bool &IsTailCall, MachinePointerInfo DstInfo,
    MachinePointerInfo SrcInfo) const {
  IsTailCall = false;
  if (AlwaysInline)
    return SDValue();
  if (DstInfo.getAddrSpace() == 0 && SrcInfo.getAddrSpace() == 0 &&
      hasNearDefaultData(DAG))
    return SDValue();
  return emitIA16MemoryCall(DAG, DL, Chain, Dst, Src, Size,
                            DstInfo.getAddrSpace(), SrcInfo.getAddrSpace(),
                            "memcpy");
}

SDValue IA16SelectionDAGInfo::EmitTargetCodeForMemmove(
    SelectionDAG &DAG, const SDLoc &DL, SDValue Chain, SDValue Dst, SDValue Src,
    SDValue Size, Align DstAlign, Align SrcAlign, bool IsVolatile,
    bool &IsTailCall, MachinePointerInfo DstInfo,
    MachinePointerInfo SrcInfo) const {
  IsTailCall = false;
  if (DstInfo.getAddrSpace() == 0 && SrcInfo.getAddrSpace() == 0 &&
      hasNearDefaultData(DAG))
    return SDValue();
  return emitIA16MemoryCall(DAG, DL, Chain, Dst, Src, Size,
                            DstInfo.getAddrSpace(), SrcInfo.getAddrSpace(),
                            "memmove");
}

SDValue IA16SelectionDAGInfo::EmitTargetCodeForMemset(
    SelectionDAG &DAG, const SDLoc &DL, SDValue Chain, SDValue Dst, SDValue Src,
    SDValue Size, Align Alignment, bool IsVolatile, bool AlwaysInline,
    bool &IsTailCall, MachinePointerInfo DstInfo) const {
  IsTailCall = false;
  if (AlwaysInline)
    return SDValue();
  if (DstInfo.getAddrSpace() == 0 && hasNearDefaultData(DAG))
    return SDValue();
  return emitIA16MemoryCall(DAG, DL, Chain, Dst, Src, Size,
                            DstInfo.getAddrSpace(), 0, "memset");
}
