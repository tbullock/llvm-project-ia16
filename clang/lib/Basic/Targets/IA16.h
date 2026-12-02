//===--- IA16.h - Declare IA-16 target feature support ----------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_BASIC_TARGETS_IA16_H
#define LLVM_CLANG_LIB_BASIC_TARGETS_IA16_H

#include "clang/Basic/TargetInfo.h"
#include "clang/Basic/TargetOptions.h"
#include "llvm/Support/Compiler.h"
#include "llvm/TargetParser/IA16TargetParser.h"

namespace clang {
namespace targets {

static constexpr LangASMap IA16FarAddrSpaceMap = {
    {LangAS::Default, 1},
};

static constexpr LangASMap IA16HugeAddrSpaceMap = {
    {LangAS::Default, 2},
};

class LLVM_LIBRARY_VISIBILITY IA16TargetInfo final : public TargetInfo {
  llvm::IA16::CPUKind CPU = llvm::IA16::CPUKind::I8086;
  bool ProtectedMode = false;
  std::string MemoryModelABI;

public:
  IA16TargetInfo(const llvm::Triple &Triple, const TargetOptions &Opts);

  void getTargetDefines(const LangOptions &Opts,
                        MacroBuilder &Builder) const override;

  llvm::SmallVector<Builtin::InfosShard> getTargetBuiltins() const override;

  StringRef getABI() const override {
    return ProtectedMode && MemoryModelABI == "huge"
               ? StringRef("huge-pm")
               : StringRef(MemoryModelABI);
  }
  bool setABI(const std::string &Name) override {
    // A C invocation must not describe two different memory models.
    return Name == getABI();
  }

  // Explicit far and huge pointers are available even in near-data models.
  uint64_t getMaxPointerWidth() const override { return 32; }

  unsigned getDefaultCodeAddressSpace() const override {
    StringRef Model = getTargetOpts().CodeModel;
    return Model == "medium" || Model == "large" || Model == "huge" ? 5 : 4;
  }

  CallingConvCheckResult checkCallingConvention(CallingConv CC) const override {
    return CC == CC_C || CC == CC_X86StdCall || CC == CC_X86RegCall
               ? CCCR_OK
               : CCCR_Warning;
  }

  bool hasFeature(StringRef Feature) const override;
  bool isValidCPUName(StringRef Name) const override;
  void fillValidCPUList(SmallVectorImpl<StringRef> &Values) const override;
  bool setCPU(StringRef Name) override;
  bool handleTargetFeatures(std::vector<std::string> &Features,
                            DiagnosticsEngine &Diags) override;
  bool validateTarget(DiagnosticsEngine &Diags) const override;
  bool supportsTargetAttributeTune() const override { return true; }

  ArrayRef<const char *> getGCCRegNames() const override;
  ArrayRef<TargetInfo::GCCRegAlias> getGCCRegAliases() const override {
    return {};
  }

  bool validateAsmConstraint(const char *&Name,
                             TargetInfo::ConstraintInfo &Info) const override;
  bool validateInputSize(const llvm::StringMap<bool> &FeatureMap,
                         StringRef Constraint, unsigned Size) const override;
  bool validateOutputSize(const llvm::StringMap<bool> &FeatureMap,
                          StringRef Constraint, unsigned Size) const override;
  std::string convertConstraint(const char *&Constraint) const override;
  std::string_view getClobbers() const override { return ""; }

  BuiltinVaListKind getBuiltinVaListKind() const override {
    return TargetInfo::CharPtrBuiltinVaList;
  }

  // The IA-16 ABI guarantees only word alignment, including for 64-bit
  // scalars. Explicitly over-aligned objects use dynamic stack realignment;
  // this does not change the preferred alignment of ordinary scalar types.
  bool allowsLargerPreferedTypeAlignment() const override { return false; }

  IntType getIntTypeByWidth(unsigned BitWidth, bool IsSigned) const override;
  IntType getLeastIntTypeByWidth(unsigned BitWidth,
                                 bool IsSigned) const override;

protected:
  uint64_t getPointerWidthV(LangAS AddrSpace) const override;
  uint64_t getPointerAlignV(LangAS AddrSpace) const override;
  IntType getPtrDiffTypeV(LangAS AddrSpace) const override;
};

} // namespace targets
} // namespace clang

#endif // LLVM_CLANG_LIB_BASIC_TARGETS_IA16_H
