//===- IA16.cpp - IA-16 ABI implementation -------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "ABIInfoImpl.h"
#include "TargetInfo.h"
#include "clang/AST/Attr.h"
#include "llvm/Support/MathExtras.h"

using namespace clang;
using namespace clang::CodeGen;

namespace {

class IA16ABIInfo : public DefaultABIInfo {
public:
  explicit IA16ABIInfo(CodeGenTypes &CGT) : DefaultABIInfo(CGT) {}

  ABIArgInfo classifyReturnType(QualType Ty) const {
    if (Ty->isVoidType())
      return ABIArgInfo::getIgnore();

    uint64_t Size = getContext().getTypeSize(Ty);
    if (isAggregateTypeForABI(Ty)) {
      if (Size == 0)
        return ABIArgInfo::getIgnore();
      if (Size <= 16)
        return ABIArgInfo::getDirect(llvm::IntegerType::get(getVMContext(), 16),
                                     0, nullptr,
                                     /*CanBeFlattened=*/false);
      if (Size == 32)
        return ABIArgInfo::getDirect(llvm::IntegerType::get(getVMContext(), 32),
                                     0, nullptr,
                                     /*CanBeFlattened=*/false);
      return getNaturalAlignIndirect(Ty,
                                     /*SS-relative result object=*/3,
                                     /*ByVal=*/false);
    }

    // Scalars up to 32 bits, including float, return in DX:AX.  Wider
    // floating and integer values, along with complex values, use a
    // caller-provided SS-relative result object. Address space zero alone
    // loses stack provenance once that pointer crosses a call boundary.
    if (Ty->isAnyComplexType() || Size > 32)
      return getNaturalAlignIndirect(Ty,
                                     /*SS-relative result object=*/3,
                                     /*ByVal=*/false);

    if (isPromotableIntegerTypeForABI(Ty))
      return ABIArgInfo::getExtend(Ty);
    return ABIArgInfo::getDirect();
  }

  ABIArgInfo classifyArgumentType(QualType Ty) const {
    Ty = useFirstFieldIfTransparentUnion(Ty);

    // Under stack conventions aggregates occupy an even-sized copy in the
    // outgoing stack area. Regparm complete payloads are selected below. A
    // one- or two-word aggregate can use the same integer coercion as its
    // register return. This exposes the complete by-value payload to the
    // backend so ordinary call lowering places the words inline on the stack.
    // Larger aggregates use an LLVM byval pointer; the IA-16 call-lowering
    // layer assigns that copy's final SS-relative location.
    if (isAggregateTypeForABI(Ty)) {
      uint64_t Size = getContext().getTypeSize(Ty);
      if (Size == 0)
        return ABIArgInfo::getIgnore();
      if (Size <= 16)
        return ABIArgInfo::getDirect(llvm::IntegerType::get(getVMContext(), 16),
                                     0, nullptr,
                                     /*CanBeFlattened=*/false);
      if (Size <= 32)
        return ABIArgInfo::getDirect(llvm::IntegerType::get(getVMContext(), 32),
                                     0, nullptr,
                                     /*CanBeFlattened=*/false);
      return getNaturalAlignIndirect(Ty, getDataLayout().getAllocaAddrSpace(),
                                     /*ByVal=*/true);
    }

    if (isPromotableIntegerTypeForABI(Ty))
      return ABIArgInfo::getExtend(Ty);
    return ABIArgInfo::getDirect();
  }

  void computeInfo(CGFunctionInfo &FI) const override {
    if (!getCXXABI().classifyReturnType(FI))
      FI.getReturnInfo() = classifyReturnType(FI.getReturnType());
    for (auto &Arg : FI.arguments()) {
      QualType Ty = useFirstFieldIfTransparentUnion(Arg.type);
      if (FI.getCallingConvention() == llvm::CallingConv::X86_RegCall &&
          isAggregateTypeForABI(Ty) && getContext().getTypeSize(Ty)) {
        uint64_t Size = getContext().getTypeSize(Ty);
        if (Size <= 16 || Size == 32) {
          Arg.info = classifyArgumentType(Ty);
          // Complete one/two-word aggregate payloads can use successive
          // registers as a unit. The inreg marker distinguishes that payload
          // from a 32-bit scalar, which can only use AX:DX.
          Arg.info.setInReg(true);
        } else {
          Arg.info = getNaturalAlignIndirect(
              Ty, getDataLayout().getAllocaAddrSpace(), /*ByVal=*/true);
        }
      } else
        Arg.info = classifyArgumentType(Arg.type);
    }
  }

  RValue EmitVAArg(CodeGenFunction &CGF, Address VAListAddr, QualType Ty,
                   AggValueSlot Slot) const override {
    TypeInfoChars TypeInfo = getContext().getTypeInfoInChars(Ty);
    // The ABI caps stack alignment at one word and rounds each argument to an
    // even byte count. Aggregates are present inline in the variadic area.
    TypeInfo.Align = std::min(TypeInfo.Align, CharUnits::fromQuantity(2));
    Address Addr = emitVoidPtrDirectVAArg(
        CGF, VAListAddr, CGF.ConvertTypeForMem(Ty), TypeInfo.Width,
        TypeInfo.Align, CharUnits::fromQuantity(2), /*AllowHigherAlign=*/false);
    if (Addr.getAddressSpace() == 0) {
      // A near-model va_list retains its public 16-bit cursor representation,
      // but va_start produced an offset into SS, not DS. Reinterpret that
      // offset as a stack address for the load. An addrspacecast would instead
      // preserve the physical DS-relative address and is incorrect when DS
      // differs from SS. Far/huge cursors already carry the full stack address.
      llvm::Value *Offset = CGF.Builder.CreatePtrToInt(
          Addr.emitRawPointer(CGF), CGF.Builder.getInt16Ty(), "argp.ss.offset");
      llvm::Value *StackPointer = CGF.Builder.CreateIntToPtr(
          Offset,
          llvm::PointerType::get(CGF.getLLVMContext(),
                                 /*SS-relative argument object=*/3),
          "argp.ss");
      Addr = Address(StackPointer, Addr.getElementType(), Addr.getAlignment());
    }
    return CGF.EmitLoadOfAnyValue(CGF.MakeAddrLValue(Addr, Ty), Slot);
  }
};

class IA16TargetCodeGenInfo : public TargetCodeGenInfo {
public:
  explicit IA16TargetCodeGenInfo(CodeGenTypes &CGT)
      : TargetCodeGenInfo(std::make_unique<IA16ABIInfo>(CGT)) {}

  void setTargetAttributes(const Decl *D, llvm::GlobalValue *GV,
                           CodeGenModule &CGM) const override {
    const auto *FD = dyn_cast<FunctionDecl>(D);
    auto *F = dyn_cast<llvm::Function>(GV);
    if (!FD || !F)
      return;
    if (FD->hasAttr<IA16AssumeDSDataAttr>())
      F->addFnAttr("ia16-assume-ds-data");
    if (FD->hasAttr<IA16NoAssumeDSDataAttr>())
      F->addFnAttr("ia16-no-assume-ds-data");
    if (FD->hasAttr<IA16RestoreDSAttr>())
      F->addFnAttr("ia16-restore-ds");
    if (FD->hasAttr<IA16InterruptAttr>())
      F->addFnAttr("ia16-interrupt");
    if (FD->hasAttr<IA16NearSectionAttr>())
      F->addFnAttr("ia16-near-section");
    if (FD->hasAttr<IA16FarSectionAttr>()) {
      F->addFnAttr("ia16-far-section");
      F->setSection((".fartext." + F->getName()).str());
    }
  }
};

} // namespace

std::unique_ptr<TargetCodeGenInfo>
CodeGen::createIA16TargetCodeGenInfo(CodeGenModule &CGM) {
  return std::make_unique<IA16TargetCodeGenInfo>(CGM.getTypes());
}
