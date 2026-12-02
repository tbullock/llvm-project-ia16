//===- IA16ABI.h - Protected huge IR admission -------------------*- C++
//-*-===//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef LLVM_IR_IA16ABI_H
#define LLVM_IR_IA16ABI_H

#include "llvm/ADT/SmallPtrSet.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Module.h"
#include "llvm/Support/Compiler.h"

namespace llvm {
// Validate each original policy identity before either LTO interface merges
// modules or optimizes bodies. Default software IR retains its old format.
inline StringRef validateIA16FPPolicy(const Module &M) {
  unsigned Count = 0;
  bool LegacyIA16 = M.getTargetTriple().getArch() == Triple::ia16;
  if (const NamedMDNode *Flags = M.getModuleFlagsMetadata())
    for (const MDNode *Flag : Flags->operands()) {
      if (Flag->getNumOperands() < 2)
        continue;
      const auto *Key = dyn_cast_or_null<MDString>(Flag->getOperand(1));
      if (!Key)
        continue;
      if (Key->getString() == "ia16-abi-version" &&
          Flag->getNumOperands() == 3) {
        const auto *Version =
            mdconst::dyn_extract_or_null<ConstantInt>(Flag->getOperand(2));
        LegacyIA16 |= Version && Version->getBitWidth() == 32 &&
                      (Version->getZExtValue() == 0x500 ||
                       Version->getZExtValue() == 0x600);
      }
      if (Key->getString() != "ia16-fp-policy")
        continue;
      if (++Count != 1 || Flag->getNumOperands() != 3)
        return "invalid IA-16 FP policy module flag";
      const auto *Behavior =
          mdconst::dyn_extract_or_null<ConstantInt>(Flag->getOperand(0));
      const auto *Name = dyn_cast_or_null<MDString>(Flag->getOperand(2));
      if (!Behavior || Behavior->getBitWidth() != 32 ||
          Behavior->getZExtValue() != Module::Error || !Name)
        return "invalid IA-16 FP policy module flag";
      if (Name->getString() != "soft")
        return "IA-16 automatic/required FP runtime requires native object "
               "input";
    }
  // Also reject exact runtime descriptors in older compiler-produced module
  // assembly. Arbitrary hand-written assembly is not a bitcode identity format.
  if (!LegacyIA16)
    return {};
  for (const auto &Fragment : M.getModuleInlineAsm()) {
    StringRef Assembly = Fragment.Asm;
    if (Assembly.contains(
            "IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=") ||
        Assembly.contains(
            "IA16-RT:1;provider=dos33;machine=pc;fp=required;model="))
      return "IA-16 automatic/required FP runtime requires native object input";
  }
  return {};
}

// Admission may precede the generic verifier (including opt -disable-verify).
// Read keys defensively rather than using Module's verified-metadata accessor.
inline Metadata *getIA16ABIFlag(const Module &M, StringRef Key) {
  const NamedMDNode *Flags = M.getModuleFlagsMetadata();
  if (!Flags)
    return nullptr;
  for (const MDNode *Flag : Flags->operands()) {
    if (Flag->getNumOperands() != 3)
      continue;
    const auto *Name = dyn_cast_or_null<MDString>(Flag->getOperand(1));
    if (Name && Name->getString() == Key)
      return Flag->getOperand(2);
  }
  return nullptr;
}

/// Read the original module's explicit PMTEST runtime identity. A module
/// without the flag is valid IR, including for a different target. Selection
/// of an untagged module for a PMTEST link is a linker policy decision.
LLVM_ABI StringRef validateIA16RuntimeIdentity(const Module &M,
                                               StringRef &Identity);

inline bool isIA16ProtectedHuge(const Module &M) {
  const auto *ABI = dyn_cast_or_null<MDString>(getIA16ABIFlag(M, "target-abi"));
  return ABI && ABI->getString() == "huge-pm";
}

inline bool isIA16SectionFamily(StringRef Name, StringRef Family) {
  return Name == Family || (Name.starts_with(Family) &&
                            Name.drop_front(Family.size()).starts_with("."));
}

inline bool isIA16SplitNearData(const Module &M) {
  const auto *ABI = dyn_cast_or_null<MDString>(getIA16ABIFlag(M, "target-abi"));
  return ABI && (ABI->getString() == "compact" || ABI->getString() == "large");
}

// ELF COMMON carries no near/SS storage identity. Check original IR before IPO
// can erase an unsupported definition; section selection cannot repair COMMON.
inline StringRef validateIA16GlobalStorage(const Module &M) {
  if (M.getTargetTriple().getArch() != Triple::ia16)
    return {};
  const bool SplitNear = isIA16SplitNearData(M);
  const auto *Mode = mdconst::dyn_extract_or_null<ConstantInt>(
      getIA16ABIFlag(M, "ia16-protected-mode"));
  const auto *ABI = dyn_cast_or_null<MDString>(getIA16ABIFlag(M, "target-abi"));
  const bool LegacyProtected =
      Mode && !Mode->isZero() && !isIA16ProtectedHuge(M);
  const bool DefaultNear =
      !ABI || ABI->getString() == "small" || ABI->getString() == "medium";
  for (const GlobalVariable &G : M.globals()) {
    if (!G.hasInitializer() || G.getName() == "llvm.used" ||
        G.getName() == "llvm.compiler.used")
      continue;
    if (G.getAddressSpace() == 3)
      return "IA-16 static SS storage requires an unsupported placement and "
             "initialization contract";
    const unsigned AS = G.getAddressSpace();
    if (AS != 0 && AS != 1)
      continue;
    if (SplitNear && AS == 0 && G.hasCommonLinkage())
      return "IA-16 near COMMON storage in compact/large is unsupported; use "
             "-fno-common";
    const bool NearBSS =
        G.hasSection() && isIA16SectionFamily(G.getSection(), ".nearbss");
    const bool NearData =
        G.hasSection() && isIA16SectionFamily(G.getSection(), ".neardata");
    if (NearBSS && !G.getInitializer()->isNullValue())
      return "IA-16 .nearbss requires a zero initializer";
    if (AS == 1 && LegacyProtected) {
      if (NearBSS || NearData)
        return "IA-16 legacy protected AS1 near storage requires unsupported "
               "static selector construction";
      if (DefaultNear &&
          (!G.hasSection() || isIA16SectionFamily(G.getSection(), ".data") ||
           isIA16SectionFamily(G.getSection(), ".bss") ||
           isIA16SectionFamily(G.getSection(), ".rodata")))
        return "IA-16 legacy protected AS1 ordinary storage requires a "
               "selector-bearing far section";
    }
    if (SplitNear && AS == 0 && G.hasSection() && !NearBSS && !NearData)
      return "IA-16 compact/large near storage requires .neardata or .nearbss "
             "sections";
  }
  for (const GlobalAlias &A : M.aliases()) {
    if (A.getAddressSpace() == 3)
      return "IA-16 static SS alias requires an unsupported storage contract";
    if (!SplitNear || A.getAddressSpace() != 0)
      continue;
    const GlobalObject *Base = A.getAliaseeObject();
    if (Base && Base->getAddressSpace() == 1 && Base->hasSection() &&
        (isIA16SectionFamily(Base->getSection(), ".neardata") ||
         isIA16SectionFamily(Base->getSection(), ".nearbss")))
      return "IA-16 cross-address-space near aliases are unsupported; use a "
             "pointer view";
    if (!Base || Base->getAddressSpace() != 0)
      return "IA-16 near alias requires proven DS storage";
  }
  return {};
}

// The signed index width bounds each allocated object, not its segment/arena.
// Inspect original IR before optimization can discard an invalid allocation.
inline StringRef validateIA16AllocatedObjects(const Module &M) {
  if (M.getTargetTriple().getArch() != Triple::ia16)
    return {};
  // The index width bounds each allocated object, not its containing arena.
  // Dynamic allocation sizes retain this precondition at runtime.
  auto CheckAllocation = [&](Type *Ty, unsigned AS,
                             const ConstantInt *Count) -> StringRef {
    if ((AS != 0 && AS != 1 && AS != 3) || !Ty->isSized())
      return {};
    TypeSize Size = M.getDataLayout().getTypeAllocSize(Ty);
    if (Size.isScalable())
      return "IA-16 does not support scalable narrow allocations";
    if (!Count)
      return {};
    uint64_t Bytes = Size.getFixedValue();
    if (Bytes && Count->getValue().getLimitedValue(32768) > 32767 / Bytes)
      return "IA-16 narrow allocated object exceeds 32767 bytes";
    return {};
  };
  const auto *One = ConstantInt::get(Type::getInt32Ty(M.getContext()), 1);
  for (const GlobalVariable &G : M.globals())
    if (G.hasInitializer())
      if (StringRef E =
              CheckAllocation(G.getValueType(), G.getAddressSpace(), One);
          !E.empty())
        return E;
  for (const Function &F : M) {
    for (unsigned N = 0; N != F.arg_size(); ++N)
      if (Type *Ty = F.getParamByValType(N))
        if (StringRef E = CheckAllocation(Ty, 3, One); !E.empty())
          return E;
    for (const BasicBlock &BB : F)
      for (const Instruction &I : BB) {
        if (const auto *A = dyn_cast<AllocaInst>(&I))
          if (StringRef E =
                  CheckAllocation(A->getAllocatedType(), A->getAddressSpace(),
                                  dyn_cast<ConstantInt>(A->getArraySize()));
              !E.empty())
            return E;
        if (const auto *Arg = dyn_cast<VAArgInst>(&I))
          if (StringRef E = CheckAllocation(Arg->getType(), 3, One); !E.empty())
            return E;
        if (const auto *Call = dyn_cast<CallBase>(&I))
          for (unsigned N = 0; N != Call->arg_size(); ++N)
            if (Type *Ty = Call->getParamByValType(N))
              if (StringRef E = CheckAllocation(Ty, 3, One); !E.empty())
                return E;
      }
  }
  return {};
}

// An IA16-specific format contract shared by input drivers, not a replacement
// for the IR verifier or general LLVM pointer semantics. Run before optimizing.
inline StringRef validateIA16ProtectedHugeIR(const Module &M,
                                             bool CheckPlacement = true) {
  if (StringRef E = validateIA16AllocatedObjects(M); !E.empty())
    return E;
  if (StringRef E = validateIA16GlobalStorage(M); !E.empty())
    return E;
  // A weaker merge policy must never let a raw input override another ABI.
  if (M.getTargetTriple().getArch() == Triple::ia16 || isIA16ProtectedHuge(M)) {
    if (const NamedMDNode *Flags = M.getModuleFlagsMetadata())
      for (const MDNode *Flag : Flags->operands()) {
        if (Flag->getNumOperands() != 3)
          return "IA-16 module flags require three operands";
        const auto *Name = dyn_cast_or_null<MDString>(Flag->getOperand(1));
        if (!Name)
          return "IA-16 module flag keys require strings";
        StringRef Key = Name->getString();
        if (Key != "target-abi" && Key != "ia16-abi-version" &&
            Key != "ia16-protected-mode" && Key != "ia16-memory-model")
          continue;
        const auto *Behavior =
            mdconst::dyn_extract_or_null<ConstantInt>(Flag->getOperand(0));
        if (!Behavior || Behavior->getBitWidth() != 32 ||
            Behavior->getZExtValue() != Module::Error)
          return "IA-16 ABI identity flags require Error merge behavior";
        if ((Key == "target-abi" || Key == "ia16-memory-model") &&
            !isa_and_nonnull<MDString>(Flag->getOperand(2)))
          return "IA-16 ABI and memory-model flags require string values";
      }
  }
  const auto *Version = mdconst::dyn_extract_or_null<ConstantInt>(
      getIA16ABIFlag(M, "ia16-abi-version"));
  const auto *ABI = dyn_cast_or_null<MDString>(getIA16ABIFlag(M, "target-abi"));
  bool Huge = ABI && ABI->getString() == "huge-pm";
  if (!Huge && (!Version || Version->getBitWidth() != 32 ||
                Version->getZExtValue() != 0x600))
    return {};
  if (M.getTargetTriple().getArch() != Triple::ia16)
    return "IA-16 protected huge requires an IA16 input triple";
  if (!Huge || !Version || Version->getBitWidth() != 32 ||
      Version->getZExtValue() != 0x600)
    return "IA-16 protected huge requires target-abi huge-pm and ABI version "
           "0.6";
  const auto *Mode = mdconst::dyn_extract_or_null<ConstantInt>(
      getIA16ABIFlag(M, "ia16-protected-mode"));
  if (!Mode || Mode->getBitWidth() != 32 || Mode->getZExtValue() != 1)
    return "IA-16 huge-pm requires explicit protected mode";
  if (const auto *Model =
          dyn_cast_or_null<MDString>(getIA16ABIFlag(M, "ia16-memory-model"));
      Model && Model->getString() != "huge")
    return "IA-16 huge-pm requires the huge C memory model";
  if (M.getDataLayout().getStringRepresentation() !=
      M.getTargetTriple().computeDataLayout("huge-pm"))
    return "IA-16 protected huge input data layout must use integral AS2 and "
           "G2";

  auto CheckBits = [](unsigned AS, const Value *V) -> StringRef {
    const auto *Bits = dyn_cast<ConstantInt>(V);
    if (!Bits)
      return {};
    uint64_t Value = Bits->getValue().zextOrTrunc(32).getZExtValue();
    if (AS == 2 && Value && (Value < 0x10000 || Value >= 0x10000000))
      return "IA-16 protected huge logical pointer exceeds its 28-bit domain";
    if (AS == 1 && Value && ((Value >> 16) == 0 || (Value & 0x000f0000)))
      return "IA-16 protected huge AS1 requires a canonical nonzero selector "
             "divisible by 16";
    return {};
  };
  auto CheckCast = [](unsigned Src, unsigned Dst) -> StringRef {
    if ((Src >= 4) != (Dst >= 4))
      return "IA-16 protected huge code/data conversion is unsupported";
    return {};
  };
  SmallPtrSet<const Constant *, 32> Seen;
  SmallVector<const Constant *, 32> Pending;
  for (const GlobalVariable &G : M.globals()) {
    if (CheckPlacement && G.getAlign().valueOrOne() > Align(16))
      return "IA-16 protected huge data placement alignment exceeds 16 bytes";
    if (G.hasInitializer())
      Pending.push_back(G.getInitializer());
  }
  for (const GlobalAlias &A : M.aliases())
    Pending.push_back(A.getAliasee());
  for (const GlobalIFunc &I : M.ifuncs())
    Pending.push_back(I.getResolver());
  for (const Function &F : M) {
    if (F.hasPrefixData())
      Pending.push_back(F.getPrefixData());
    if (F.hasPrologueData())
      Pending.push_back(F.getPrologueData());
    if (F.hasPersonalityFn())
      Pending.push_back(F.getPersonalityFn());
    Attribute Features = F.getFnAttribute("target-features");
    if (Features.isValid() &&
        Features.getValueAsString().contains("-protected-mode"))
      return "IA-16 function protected mode differs from module ABI";
    for (const BasicBlock &BB : F)
      for (const Instruction &I : BB) {
        if (const auto *A = dyn_cast<AllocaInst>(&I)) {
          if (CheckPlacement && A->getAlign() > Align(16))
            return "IA-16 protected huge stack placement alignment exceeds 16 "
                   "bytes";
        }
        if (const auto *C = dyn_cast<IntToPtrInst>(&I))
          if (StringRef E = CheckBits(C->getAddressSpace(), C->getOperand(0));
              !E.empty())
            return E;
        if (const auto *C = dyn_cast<AddrSpaceCastInst>(&I))
          if (StringRef E =
                  CheckCast(C->getSrcAddressSpace(), C->getDestAddressSpace());
              !E.empty())
            return E;
        for (const Use &U : I.operands())
          if (const auto *C = dyn_cast<Constant>(U.get()))
            Pending.push_back(C);
      }
  }
  while (!Pending.empty()) {
    const Constant *C = Pending.pop_back_val();
    if (!Seen.insert(C).second || isa<GlobalValue>(C))
      continue;
    if (const auto *CE = dyn_cast<ConstantExpr>(C);
        CE && CE->getOpcode() == Instruction::IntToPtr)
      if (StringRef E = CheckBits(CE->getType()->getPointerAddressSpace(),
                                  CE->getOperand(0));
          !E.empty())
        return E;
    if (const auto *CE = dyn_cast<ConstantExpr>(C);
        CE && CE->getOpcode() == Instruction::AddrSpaceCast)
      if (StringRef E =
              CheckCast(CE->getOperand(0)->getType()->getPointerAddressSpace(),
                        CE->getType()->getPointerAddressSpace());
          !E.empty())
        return E;
    for (const Use &U : C->operands())
      if (const auto *Nested = dyn_cast<Constant>(U.get()))
        Pending.push_back(Nested);
  }
  return {};
}
} // namespace llvm
#endif
