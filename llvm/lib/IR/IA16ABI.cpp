//===- IA16ABI.cpp - IA-16 module runtime identity ------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "llvm/IR/IA16ABI.h"
#include "llvm/TargetParser/IA16TargetParser.h"

using namespace llvm;

StringRef llvm::validateIA16RuntimeIdentity(const Module &M,
                                            StringRef &Identity) {
  Identity = {};
  const NamedMDNode *Flags = M.getModuleFlagsMetadata();
  if (!Flags)
    return {};
  for (const MDNode *Flag : Flags->operands()) {
    if (Flag->getNumOperands() < 2)
      continue;
    const auto *Key = dyn_cast_or_null<MDString>(Flag->getOperand(1));
    if (!Key || Key->getString() != "ia16-runtime-identity")
      continue;
    if (!Identity.empty() || Flag->getNumOperands() != 3)
      return "invalid IA-16 runtime identity module flag";
    const auto *Behavior =
        mdconst::dyn_extract_or_null<ConstantInt>(Flag->getOperand(0));
    const auto *Value = dyn_cast_or_null<MDString>(Flag->getOperand(2));
    if (!Behavior || Behavior->getBitWidth() != 32 ||
        Behavior->getZExtValue() != Module::Error || !Value ||
        Value->getString().empty())
      return "IA-16 runtime identity requires an Error string module flag";
    Identity = Value->getString();
  }
  if (Identity.empty())
    return {};
  if (M.getTargetTriple().getArch() != Triple::ia16)
    return "IA-16 PMTEST runtime identity requires an IA16 input triple";
  StringRef Model = IA16::getPMTestSoftRuntimeModel(Identity);
  if (Model.empty())
    return "unsupported IA-16 PMTEST bitcode runtime identity";
  auto RequiredFlag = [&](StringRef Name) -> Metadata * {
    Metadata *Result = nullptr;
    for (const MDNode *Flag : Flags->operands()) {
      if (Flag->getNumOperands() < 2)
        continue;
      const auto *Key = dyn_cast_or_null<MDString>(Flag->getOperand(1));
      if (!Key || Key->getString() != Name)
        continue;
      if (Result || Flag->getNumOperands() != 3)
        return nullptr;
      const auto *Behavior =
          mdconst::dyn_extract_or_null<ConstantInt>(Flag->getOperand(0));
      if (!Behavior || Behavior->getBitWidth() != 32 ||
          Behavior->getZExtValue() != Module::Error)
        return nullptr;
      Result = Flag->getOperand(2);
    }
    return Result;
  };
  auto StringFlag = [&](StringRef Name) -> StringRef {
    const auto *Value = dyn_cast_or_null<MDString>(RequiredFlag(Name));
    return Value ? Value->getString() : StringRef();
  };
  auto IntegerFlagIs = [&](StringRef Name, uint32_t Expected) {
    const auto *Value =
        mdconst::dyn_extract_or_null<ConstantInt>(RequiredFlag(Name));
    return Value && Value->getBitWidth() == 32 &&
           Value->getZExtValue() == Expected;
  };
  StringRef ABI = Model == "huge" ? StringRef("huge-pm") : Model;
  if (StringFlag("ia16-memory-model") != Model ||
      StringFlag("target-abi") != ABI)
    return "IA-16 PMTEST runtime identity disagrees with the memory model or "
           "target ABI";
  if (!IntegerFlagIs("ia16-protected-mode", 1) ||
      !IntegerFlagIs("ia16-abi-version", Model == "huge" ? 0x600 : 0x500))
    return "IA-16 PMTEST runtime identity requires matching protected mode and "
           "ABI version";
  if (M.getDataLayout().getStringRepresentation() !=
      M.getTargetTriple().computeDataLayout(ABI))
    return "IA-16 PMTEST runtime identity disagrees with the input data layout";
  if (StringFlag("ia16-fp-policy") != "soft")
    return "IA-16 PMTEST bitcode requires an explicit software FP policy";
  for (const Function &F : M) {
    Attribute CPU = F.getFnAttribute("target-cpu");
    if (CPU.isValid() &&
        IA16::parseCPU(CPU.getValueAsString()) != IA16::CPUKind::I80286)
      return "IA-16 PMTEST bitcode requires an 80286 function target CPU";
    Attribute Features = F.getFnAttribute("target-features");
    if (Features.isValid() &&
        Features.getValueAsString().contains("-protected-mode"))
      return "IA-16 function protected mode differs from module ABI";
  }
  return {};
}
