//===--- IA16.cpp - Implement IA-16 target feature support ---------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16.h"
#include "clang/Basic/Diagnostic.h"
#include "clang/Basic/MacroBuilder.h"
#include "clang/Basic/TargetBuiltins.h"
#include "llvm/ADT/StringSwitch.h"

using namespace clang;
using namespace clang::targets;

static constexpr int NumBuiltins =
    IA16::LastTSBuiltin - Builtin::FirstTSBuiltin;
static constexpr llvm::StringTable BuiltinStrings =
    CLANG_BUILTIN_STR_TABLE_START
#define BUILTIN CLANG_BUILTIN_STR_TABLE
#include "clang/Basic/BuiltinsIA16.def"
    ;
static constexpr auto BuiltinInfos = Builtin::MakeInfos<NumBuiltins>({
#define BUILTIN CLANG_BUILTIN_ENTRY
#include "clang/Basic/BuiltinsIA16.def"
});

llvm::SmallVector<Builtin::InfosShard>
IA16TargetInfo::getTargetBuiltins() const {
  return {{&BuiltinStrings, BuiltinInfos}};
}

IA16TargetInfo::IA16TargetInfo(const llvm::Triple &Triple,
                               const TargetOptions &Opts)
    : TargetInfo(Triple),
      MemoryModelABI(Opts.CodeModel == "default" ? "small" : Opts.CodeModel) {
  bool IsFarDataModel =
      Opts.CodeModel == "compact" || Opts.CodeModel == "large";
  bool IsHugeModel = Opts.CodeModel == "huge";
  if (IsFarDataModel)
    AddrSpaceMap = &IA16FarAddrSpaceMap;
  else if (IsHugeModel)
    AddrSpaceMap = &IA16HugeAddrSpaceMap;
  for (StringRef Feature : Opts.FeaturesAsWritten) {
    if (Feature == "+protected-mode")
      ProtectedMode = true;
    else if (Feature == "-protected-mode")
      ProtectedMode = false;
  }
  TLSSupported = false;
  HasFloat128 = false;
  HasLongDouble = true;
  HasUnalignedAccess = true;

  BoolWidth = BoolAlign = 8;
  ShortWidth = ShortAlign = 16;
  IntWidth = IntAlign = 16;
  LongWidth = 32;
  LongAlign = 16;
  LongLongWidth = 64;
  LongLongAlign = 16;
  FloatWidth = 32;
  FloatAlign = 16;
  DoubleWidth = LongDoubleWidth = 64;
  DoubleAlign = LongDoubleAlign = 16;
  DoubleFormat = LongDoubleFormat = &llvm::APFloat::IEEEdouble();

  PointerWidth = IsFarDataModel || IsHugeModel ? 32 : 16;
  PointerAlign = 16;
  SuitableAlign = 16;
  DefaultAlignForAttributeAligned = 16;
  MaxVectorAlign = 16;

  // ABI v0.4 counts and alignment results must represent segmented extents.
  SizeType = UnsignedLong;
  PtrDiffType = IsHugeModel ? SignedLong : SignedInt;
  IntPtrType = PointerWidth == 32 ? SignedLong : SignedInt;
  IntMaxType = SignedLongLong;
  Int16Type = SignedInt;
  Int64Type = SignedLongLong;
  WCharType = SignedInt;
  WIntType = UnsignedInt;
  Char16Type = UnsignedInt;
  Char32Type = UnsignedLong;
  SigAtomicType = SignedInt;

  MaxAtomicPromoteWidth = MaxAtomicInlineWidth = 0;
  resetDataLayout();
}

bool IA16TargetInfo::hasFeature(StringRef Feature) const {
  return Feature == "ia16" || Feature == "i86" ||
         (Feature == "protected-mode" && ProtectedMode) ||
         (Feature == "protected-huge" && getABI() == "huge-pm");
}

bool IA16TargetInfo::isValidCPUName(StringRef Name) const {
  return llvm::IA16::parseCPU(Name) != llvm::IA16::CPUKind::Invalid;
}

void IA16TargetInfo::fillValidCPUList(
    SmallVectorImpl<StringRef> &Values) const {
  llvm::IA16::fillValidCPUList(Values);
}

bool IA16TargetInfo::setCPU(StringRef Name) {
  llvm::IA16::CPUKind Parsed = llvm::IA16::parseCPU(Name);
  if (Parsed == llvm::IA16::CPUKind::Invalid)
    return false;
  CPU = Parsed;
  return true;
}

bool IA16TargetInfo::handleTargetFeatures(std::vector<std::string> &Features,
                                          DiagnosticsEngine &Diags) {
  for (StringRef Feature : Features) {
    if (Feature == "+protected-mode")
      ProtectedMode = true;
    else if (Feature == "-protected-mode")
      ProtectedMode = false;
  }
  if (ProtectedMode && CPU != llvm::IA16::CPUKind::I80286) {
    Diags.Report(diag::err_invalid_feature_combination)
        << "IA-16 protected mode requires -march=i80286 or -march=i286";
    return false;
  }
  resetDataLayout();
  return true;
}

bool IA16TargetInfo::validateTarget(DiagnosticsEngine &Diags) const {
  StringRef FPPolicy = getTargetOpts().IA16FPPolicy;
  if (!FPPolicy.empty() && FPPolicy != "soft" && FPPolicy != "auto" &&
      FPPolicy != "required") {
    unsigned ID = Diags.getCustomDiagID(
        DiagnosticsEngine::Error, "invalid IA-16 floating-point policy '%0'");
    Diags.Report(ID) << FPPolicy;
    return false;
  }
  StringRef Model = getTargetOpts().CodeModel;
  if (!llvm::is_contained(
          {"default", "tiny", "small", "medium", "compact", "large", "huge"},
          Model)) {
    unsigned DiagID = Diags.getCustomDiagID(
        DiagnosticsEngine::Error,
        "unsupported argument '%0' to option '-mcmodel=' for target '%1'");
    Diags.Report(DiagID) << Model << getTriple().getTriple();
    return false;
  }

  StringRef Identity = getTargetOpts().IA16RuntimeIdentity;
  if (Identity.empty())
    return true;
  StringRef RuntimeModel = llvm::IA16::getPMTestSoftRuntimeModel(Identity);
  if (RuntimeModel.empty()) {
    unsigned ID = Diags.getCustomDiagID(
        DiagnosticsEngine::Error,
        "invalid IA-16 PMTEST software runtime identity '%0'");
    Diags.Report(ID) << Identity;
    return false;
  }
  StringRef RuntimeABI = RuntimeModel == "huge" ? "huge-pm" : RuntimeModel;
  if (!ProtectedMode || getABI() != RuntimeABI ||
      (!FPPolicy.empty() && FPPolicy != "soft")) {
    unsigned ID =
        Diags.getCustomDiagID(DiagnosticsEngine::Error,
                              "IA-16 runtime identity requires protected mode, "
                              "matching memory model ABI and software FP");
    Diags.Report(ID);
    return false;
  }
  return true;
}

ArrayRef<const char *> IA16TargetInfo::getGCCRegNames() const {
  static const char *const GCCRegNames[] = {
      "ax", "dx", "cx", "bx", "si", "di", "bp", "sp", "cs", "ds",
      "es", "ss", "al", "ah", "dl", "dh", "cl", "ch", "bl", "bh"};
  return llvm::ArrayRef(GCCRegNames);
}

bool IA16TargetInfo::validateAsmConstraint(
    const char *&Name, TargetInfo::ConstraintInfo &Info) const {
  switch (*Name) {
  case 'a': // AX, AL, or AH.
  case 'b': // BX, BL, or BH.
  case 'c': // CX, CL, or CH.
  case 'd': // DX, DL, or DH.
  case 'S': // SI.
  case 'D': // DI.
  case 'q': // Any byte-addressable general register.
  case 'R': // Any general IA-16 register.
    Info.setAllowsRegister();
    return true;
  case 'A': // DX:AX pair.
    Info.setAllowsRegister();
    return true;
  case 'I': // Constant shift count accepted by 80186 and later.
    Info.setRequiresImmediate(0, 31);
    return true;
  case 'J': // Constant zero.
    Info.setRequiresImmediate(0);
    return true;
  case 'K': // Signed 8-bit constant.
    Info.setRequiresImmediate(-128, 127);
    return true;
  case 'L': // Unsigned 8-bit constant.
    Info.setRequiresImmediate(0, 255);
    return true;
  default:
    return false;
  }
}

bool IA16TargetInfo::validateInputSize(const llvm::StringMap<bool> &,
                                       StringRef Constraint,
                                       unsigned Size) const {
  switch (Constraint.front()) {
  case 'a':
  case 'b':
  case 'c':
  case 'd':
  case 'r':
  case 'q':
  case 'R':
    return Size == 8 || Size == 16;
  case 'S':
  case 'D':
    return Size == 16;
  case 'A':
    return Size == 16 || Size == 32;
  default:
    return true;
  }
}

bool IA16TargetInfo::validateOutputSize(const llvm::StringMap<bool> &FeatureMap,
                                        StringRef Constraint,
                                        unsigned Size) const {
  return validateInputSize(FeatureMap, Constraint.ltrim("=+&"), Size);
}

std::string IA16TargetInfo::convertConstraint(const char *&Constraint) const {
  switch (*Constraint) {
  case 'a':
    return "{ax}";
  case 'b':
    return "{bx}";
  case 'c':
    return "{cx}";
  case 'd':
    return "{dx}";
  case 'S':
    return "{si}";
  case 'D':
    return "{di}";
  default:
    return std::string(1, *Constraint);
  }
}

TargetInfo::IntType IA16TargetInfo::getIntTypeByWidth(unsigned BitWidth,
                                                      bool IsSigned) const {
  if (BitWidth == 16)
    return IsSigned ? SignedInt : UnsignedInt;
  return TargetInfo::getIntTypeByWidth(BitWidth, IsSigned);
}

TargetInfo::IntType
IA16TargetInfo::getLeastIntTypeByWidth(unsigned BitWidth, bool IsSigned) const {
  if (BitWidth == 16)
    return IsSigned ? SignedInt : UnsignedInt;
  return TargetInfo::getLeastIntTypeByWidth(BitWidth, IsSigned);
}

uint64_t IA16TargetInfo::getPointerWidthV(LangAS AddrSpace) const {
  switch (getTargetAddressSpace(AddrSpace)) {
  case 1: // Far data.
  case 2: // Huge data.
  case 5: // Far code.
    return 32;
  default:
    return 16;
  }
}

uint64_t IA16TargetInfo::getPointerAlignV(LangAS AddrSpace) const { return 16; }

TargetInfo::IntType IA16TargetInfo::getPtrDiffTypeV(LangAS AddrSpace) const {
  return getTargetAddressSpace(AddrSpace) == 2 ? SignedLong : SignedInt;
}

static void defineCPUNameMacro(MacroBuilder &Builder, StringRef Prefix,
                               llvm::IA16::CPUKind CPU) {
  Builder.defineMacro(
      (Prefix + llvm::IA16::getCanonicalCPUName(CPU).upper()).str());
}

void IA16TargetInfo::getTargetDefines(const LangOptions &Opts,
                                      MacroBuilder &Builder) const {
  // gcc-ia16 uses this date-valued macro as its compatibility version.
  Builder.defineMacro("__ia16__", "20240218L");
  Builder.defineMacro("__IA16__");
  StringRef FPPolicy = getTargetOpts().IA16FPPolicy;
  Builder.defineMacro("__IA16_FP_POLICY__", FPPolicy == "required" ? "2"
                                            : FPPolicy == "auto"   ? "1"
                                                                   : "0");
  if (!getTargetOpts().IA16RuntimeIdentity.empty())
    Builder.defineMacro("__IA16_RUNTIME_IDENTITY__",
                        "\"" + getTargetOpts().IA16RuntimeIdentity + "\"");
  Builder.defineMacro("__IA16_ABI_VERSION__",
                      getABI() == "huge-pm" ? "0x000600" : "0x000500");
  Builder.defineMacro("__X86__");
  Builder.defineMacro("__I86__");
  Builder.defineMacro("__i86");
  Builder.defineMacro("_M_I86");

  unsigned MachineLevel = CPU == llvm::IA16::CPUKind::I80286     ? 200
                          : llvm::IA16::getCPUFeatures(CPU) != 0 ? 100
                                                                 : 0;
  Builder.defineMacro("_M_IX86", Twine(MachineLevel));
  defineCPUNameMacro(Builder, "__IA16_ARCH_", CPU);

  llvm::IA16::CPUKind TuneCPU = CPU;
  if (!getTargetOpts().TuneCPU.empty())
    TuneCPU = llvm::IA16::parseCPU(getTargetOpts().TuneCPU);
  defineCPUNameMacro(Builder, "__IA16_TUNE_", TuneCPU);

  uint32_t Features = llvm::IA16::getCPUFeatures(CPU);
  if (Features & llvm::IA16::FeatureShiftImmediate)
    Builder.defineMacro("__IA16_FEATURE_SHIFT_IMM");
  if (Features & llvm::IA16::FeaturePushImmediate)
    Builder.defineMacro("__IA16_FEATURE_PUSH_IMM");
  if (Features & llvm::IA16::FeatureIMulImmediate)
    Builder.defineMacro("__IA16_FEATURE_IMUL_IMM");
  if (Features & llvm::IA16::FeaturePUSHA)
    Builder.defineMacro("__IA16_FEATURE_PUSHA");
  if (Features & llvm::IA16::FeatureEnterLeave)
    Builder.defineMacro("__IA16_FEATURE_ENTER_LEAVE");
  if (Features & llvm::IA16::FeatureProtectedMode)
    Builder.defineMacro("__IA16_FEATURE_80286");
  if (ProtectedMode)
    Builder.defineMacro("__IA16_PROTECTED_MODE__");
  else
    Builder.defineMacro("__IA16_REAL_MODE__");

  // The initial frontend exposes the ABI address spaces through Clang's GNU
  // address_space attribute. Dedicated spellings are added by Sema later.
  Builder.defineMacro("__FAR");
  Builder.defineMacro("__SEG_SS");
  Builder.defineMacro("__far", "__attribute__((address_space(1)))");
  Builder.defineMacro("__huge", "__attribute__((address_space(2)))");
  Builder.defineMacro("__seg_ss", "__attribute__((address_space(3)))");
  Builder.defineMacro("__near", "__attribute__((address_space(0)))");

  std::string Model = getTargetOpts().CodeModel;
  if (Model.empty() || Model == "default")
    Model = "small";
  StringRef ModelName =
      llvm::StringSwitch<StringRef>(Model)
          .Cases({"tiny", "small", "medium", "compact", "large", "huge"}, Model)
          .Default("small");
  std::string UpperModel = ModelName.upper();
  Builder.defineMacro("__IA16_CMODEL_" + UpperModel + "__");
  Builder.defineMacro("__" + UpperModel + "__");
  Builder.defineMacro("__IA16_ABI_SEGELF");

  if (Opts.C11)
    Builder.defineMacro("__STDC_NO_ATOMICS__");
}
