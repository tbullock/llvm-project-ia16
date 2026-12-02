//===-- IA16TargetMachine.cpp - IA-16 target machine ---------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16TargetMachine.h"
#include "IA16MachineFunctionInfo.h"
#include "IA16TargetTransformInfo.h"
#include "TargetInfo/IA16TargetInfo.h"
#include "llvm-c/Visibility.h"
#include "llvm/ADT/MapVector.h"
#include "llvm/ADT/SmallString.h"
#include "llvm/Analysis/ValueTracking.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/CodeGen/Passes.h"
#include "llvm/CodeGen/PseudoSourceValue.h"
#include "llvm/CodeGen/TargetLoweringObjectFileImpl.h"
#include "llvm/CodeGen/TargetPassConfig.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IA16ABI.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicInst.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Pass.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/KnownBits.h"

using namespace llvm;

unsigned
IA16TargetMachine::getAddressSpaceForPseudoSourceKind(unsigned Kind) const {
  // Fixed-stack pointer inference must retain the same SS identity as stack
  // accesses narrowed by the target DAG combine, including FI+constant.
  switch (Kind) {
  case PseudoSourceValue::Stack:
  case PseudoSourceValue::FixedStack:
    return 3;
  default:
    return CodeGenTargetMachineImpl::getAddressSpaceForPseudoSourceKind(Kind);
  }
}

namespace {
class IA16TargetLoweringObjectFile final : public TargetLoweringObjectFileELF {
public:
  MCSection *getExplicitSectionGlobal(const GlobalObject *GO, SectionKind Kind,
                                      const TargetMachine &TM) const override {
    if ((GO->getAddressSpace() == 0 || GO->getAddressSpace() == 1) &&
        isa<GlobalVariable>(GO)) {
      if (isIA16SectionFamily(GO->getSection(), ".nearbss"))
        Kind = SectionKind::getBSS();
      else if (isIA16SectionFamily(GO->getSection(), ".neardata") &&
               Kind.isBSS())
        Kind = SectionKind::getData();
    }
    return TargetLoweringObjectFileELF::getExplicitSectionGlobal(GO, Kind, TM);
  }

  MCSection *SelectSectionForGlobal(const GlobalObject *GO, SectionKind Kind,
                                    const TargetMachine &TM) const override {
    if (GO->getAddressSpace() == 0 && isa<GlobalVariable>(GO) &&
        isIA16SplitNearData(*GO->getParent())) {
      StringRef Prefix = Kind.isBSS()               ? ".nearbss"
                         : Kind.isReadOnlyWithRel() ? ".neardata.rel.ro"
                         : Kind.isReadOnly() || Kind.isMergeableConst() ||
                                 Kind.isMergeableCString()
                             ? ".neardata.ro"
                             : ".neardata";
      return selectSectionForGlobal(GO, Kind, TM, Prefix);
    }
    if (GO->getAddressSpace() != 2 || !isa<GlobalVariable>(GO))
      return TargetLoweringObjectFileELF::SelectSectionForGlobal(GO, Kind, TM);
    const bool BSS = Kind.isBSS();
    const bool ReadOnly = Kind.isReadOnly();
    return getContext().getELFSection(BSS        ? ".hugebss"
                                      : ReadOnly ? ".hugerodata"
                                                 : ".hugedata",
                                      BSS ? ELF::SHT_NOBITS : ELF::SHT_PROGBITS,
                                      ELF::SHF_ALLOC |
                                          (ReadOnly ? 0 : ELF::SHF_WRITE));
  }
};
} // namespace

extern "C" LLVM_C_ABI void LLVMInitializeIA16Target() {
  static RegisterTargetMachine<IA16TargetMachine> IA16(getTheIA16Target());
}

static Reloc::Model getIA16RelocModel(std::optional<Reloc::Model> RM) {
  return RM.value_or(Reloc::Static);
}

static CodeModel::Model getIA16CodeModel(std::optional<CodeModel::Model> CM,
                                         StringRef ABI) {
  // Clang maps the six segmented memory models onto LLVM's existing code-model
  // enum. Unlike the generic helper, IA-16 intentionally accepts Tiny.
  if (CM)
    return *CM;
  if (ABI == "tiny")
    return CodeModel::Tiny;
  if (ABI == "medium")
    return CodeModel::Medium;
  if (ABI == "large" || ABI == "huge" || ABI == "huge-pm")
    return CodeModel::Large;
  return CodeModel::Small;
}

IA16TargetMachine::IA16TargetMachine(const Target &T, const Triple &TT,
                                     StringRef CPU, StringRef FS,
                                     const TargetOptions &Options,
                                     std::optional<Reloc::Model> RM,
                                     std::optional<CodeModel::Model> CM,
                                     CodeGenOptLevel OL, bool JIT)
    : CodeGenTargetMachineImpl(
          T, TT, CPU.empty() ? "i8086" : CPU, FS, Options,
          getIA16RelocModel(RM),
          getIA16CodeModel(CM, Options.MCOptions.getABIName()), OL),
      TLOF(std::make_unique<IA16TargetLoweringObjectFile>()) {
  StringRef ABI = Options.MCOptions.getABIName();
  if (!ABI.empty() && ABI != "tiny" && ABI != "small" && ABI != "medium" &&
      ABI != "compact" && ABI != "large" && ABI != "huge" && ABI != "huge-pm")
    report_fatal_error("unsupported IA-16 memory-model ABI");
  if (CM && !ABI.empty()) {
    CodeModel::Model Required =
        ABI == "tiny"     ? CodeModel::Tiny
        : ABI == "medium" ? CodeModel::Medium
        : ABI == "large" || ABI == "huge" || ABI == "huge-pm"
            ? CodeModel::Large
            : CodeModel::Small;
    if (*CM != Required)
      report_fatal_error("IA-16 code model differs from memory-model ABI");
  }
  if (JIT)
    report_fatal_error("JIT compilation is not supported for IA-16");
  initAsmInfo();
}

IA16TargetMachine::~IA16TargetMachine() = default;

TargetTransformInfo
IA16TargetMachine::getTargetTransformInfo(const Function &F) const {
  return TargetTransformInfo(std::make_unique<IA16TTIImpl>(this, F));
}

const IA16Subtarget *
IA16TargetMachine::getSubtargetImpl(const Function &F) const {
  Attribute CPUAttr = F.getFnAttribute("target-cpu");
  Attribute TuneAttr = F.getFnAttribute("tune-cpu");
  Attribute FSAttr = F.getFnAttribute("target-features");
  StringRef CPU =
      CPUAttr.isValid() ? CPUAttr.getValueAsString() : StringRef(TargetCPU);
  if (CPU.empty())
    CPU = IA16::getDefaultCPU();
  StringRef TuneCPU = TuneAttr.isValid() ? TuneAttr.getValueAsString() : CPU;
  if (TuneCPU.empty())
    TuneCPU = CPU;
  StringRef FS =
      FSAttr.isValid() ? FSAttr.getValueAsString() : StringRef(TargetFS);

  // Execution mode is a module ABI property. Unspecified function features
  // inherit it; an explicit conflicting mode cannot change the ABI locally.
  SmallString<128> Features(FS);
  if (const auto *Mode = mdconst::extract_or_null<ConstantInt>(
          F.getParent()->getModuleFlag("ia16-protected-mode"))) {
    std::optional<bool> ExplicitMode;
    SmallVector<StringRef> Parts;
    FS.split(Parts, ',');
    for (StringRef Part : Parts) {
      if (Part == "+protected-mode")
        ExplicitMode = true;
      else if (Part == "-protected-mode")
        ExplicitMode = false;
    }
    const bool Protected = !Mode->isZero();
    if (ExplicitMode && *ExplicitMode != Protected)
      report_fatal_error(
          "IA-16 function protected mode differs from module ABI");
    if (!ExplicitMode) {
      if (!Features.empty())
        Features += ',';
      Features += Protected ? "+protected-mode" : "-protected-mode";
    }
  }
  FS = Features;

  // Delimit the components so distinct CPU, tuning and feature strings cannot
  // alias the same cache entry.
  SmallString<128> Key(CPU);
  Key += '\0';
  Key += TuneCPU;
  Key += '\0';
  Key += FS;
  auto &ST = SubtargetMap[Key];
  if (!ST)
    ST = std::make_unique<IA16Subtarget>(TargetTriple, CPU, TuneCPU, FS, *this);

  return ST.get();
}

MachineFunctionInfo *IA16TargetMachine::createMachineFunctionInfo(
    BumpPtrAllocator &Allocator, const Function &F,
    const TargetSubtargetInfo *STI) const {
  return IA16MachineFunctionInfo::create<IA16MachineFunctionInfo>(Allocator, F,
                                                                  STI);
}

namespace {
static bool containsHugeGEP(const Constant *C) {
  // A global operand denotes an address, not its initializer.
  if (isa<GlobalValue>(C))
    return false;
  if (auto *CE = dyn_cast<ConstantExpr>(C))
    if (CE->getOpcode() == Instruction::GetElementPtr &&
        CE->getType()->getPointerAddressSpace() == 2)
      return true;
  for (const Use &Op : C->operands())
    if (auto *Nested = dyn_cast<Constant>(Op.get());
        Nested && containsHugeGEP(Nested))
      return true;
  return false;
}

static bool containsHugePointerOperation(const Constant *C) {
  if (isa<GlobalValue>(C))
    return false;
  if (auto *CE = dyn_cast<ConstantExpr>(C))
    if ((CE->getOpcode() == Instruction::GetElementPtr ||
         CE->getOpcode() == Instruction::IntToPtr) &&
        CE->getType()->getPointerAddressSpace() == 2)
      return true;
  for (const Use &Op : C->operands())
    if (auto *Nested = dyn_cast<Constant>(Op.get());
        Nested && containsHugePointerOperation(Nested))
      return true;
  return false;
}

static bool containsProtectedHugeConstruction(const Constant *C) {
  if (isa<GlobalValue>(C))
    return C->getType()->isPointerTy() &&
           C->getType()->getPointerAddressSpace() == 2;
  if (auto *CE = dyn_cast<ConstantExpr>(C))
    if (CE->getOpcode() == Instruction::IntToPtr &&
        CE->getType()->getPointerAddressSpace() == 2) {
      if (auto *Value = dyn_cast<ConstantInt>(CE->getOperand(0)))
        return !Value->isZero();
      return true;
    }
  for (const Use &Op : C->operands())
    if (auto *Nested = dyn_cast<Constant>(Op.get());
        Nested && containsProtectedHugeConstruction(Nested))
      return true;
  return false;
}

// Object emission otherwise encodes a huge constant GEP by adding to the
// segment:offset representation, which is incorrect across a paragraph.
class IA16RejectHugeGlobalGEPPass final : public ModulePass {
public:
  static char ID;
  IA16RejectHugeGlobalGEPPass() : ModulePass(ID) {}

  bool runOnModule(Module &M) override {
    if (StringRef E = validateIA16AllocatedObjects(M); !E.empty())
      report_fatal_error(E);
    if (StringRef E = validateIA16GlobalStorage(M); !E.empty())
      report_fatal_error(E);
    if (M.getTargetABIFromMD() == "huge-pm") {
      if (StringRef E =
              validateIA16ProtectedHugeIR(M, /*CheckPlacement=*/false);
          !E.empty())
        report_fatal_error(E);
      return false;
    }
    const auto *Mode = mdconst::extract_or_null<ConstantInt>(
        M.getModuleFlag("ia16-protected-mode"));
    const bool ProtectedMode = Mode && !Mode->isZero();
    for (const GlobalVariable &G : M.globals())
      if (G.hasInitializer()) {
        if (ProtectedMode && containsHugeGEP(G.getInitializer()))
          report_fatal_error(
              Twine("unsupported IA-16 huge GEP in global initializer '") +
              G.getName() + "'");
        if (ProtectedMode &&
            containsProtectedHugeConstruction(G.getInitializer()))
          report_fatal_error(
              Twine("IA-16 huge pointer construction is unsupported in "
                    "protected mode in global initializer '") +
              G.getName() + "'");
      }
    if (ProtectedMode)
      for (Function &F : M)
        for (BasicBlock &BB : F)
          for (Instruction &I : BB) {
            if (auto *Cast = dyn_cast<IntToPtrInst>(&I);
                Cast && Cast->getAddressSpace() == 2 &&
                (!isa<ConstantInt>(Cast->getOperand(0)) ||
                 !cast<ConstantInt>(Cast->getOperand(0))->isZero()))
              report_fatal_error(
                  "IA-16 huge pointer construction is unsupported in "
                  "protected mode");
            for (const Use &Op : I.operands())
              if (auto *C = dyn_cast<Constant>(Op.get());
                  C && containsProtectedHugeConstruction(C))
                report_fatal_error(
                    "IA-16 huge pointer construction is unsupported in "
                    "protected mode");
          }
    return false;
  }
};

char IA16RejectHugeGlobalGEPPass::ID = 0;

// ABI v0.3 far-pointer arithmetic changes only the 16-bit offset. Generic
// lowering treats the segment:offset representation as an ordinary i32 and
// sign-extends a 16-bit GEP index into the segment word at optimized levels.
// Rebuild each AS1 GEP explicitly so the segment is preserved and only the
// offset wraps; an offset overflow remains undefined as specified by the ABI.
class IA16LowerFarGEPPass final : public FunctionPass {
public:
  static char ID;
  IA16LowerFarGEPPass() : FunctionPass(ID) {}

  bool runOnFunction(Function &F) override {
    SmallVector<GetElementPtrInst *> GEPs;
    for (BasicBlock &BB : F)
      for (Instruction &I : BB)
        if (auto *GEP = dyn_cast<GetElementPtrInst>(&I);
            GEP && GEP->getPointerAddressSpace() == 1) {
          if (GEP->getType()->isVectorTy())
            report_fatal_error("unsupported IA-16 vector far GEP");
          GEPs.push_back(GEP);
        }

    const DataLayout &DL = F.getParent()->getDataLayout();
    Type *I16 = Type::getInt16Ty(F.getContext());
    Type *I32 = Type::getInt32Ty(F.getContext());
    for (GetElementPtrInst *GEP : GEPs) {
      SmallMapVector<Value *, APInt, 4> Variables;
      APInt Constant(16, 0);
      if (!GEP->collectOffset(DL, 16, Variables, Constant))
        report_fatal_error("unsupported IA-16 far GEP index");
      IRBuilder<> B(GEP);
      Value *Base = B.CreatePtrToInt(GEP->getPointerOperand(), I32);
      Value *Offset = B.CreateTrunc(Base, I16);
      Offset = B.CreateAdd(Offset, ConstantInt::get(I16, Constant));
      for (const auto &[Index, Scale] : Variables) {
        Value *Term = B.CreateIntCast(Index, I16, true);
        Offset = B.CreateAdd(Offset,
                             B.CreateMul(Term, ConstantInt::get(I16, Scale)));
      }
      Value *Encoded =
          B.CreateOr(B.CreateAnd(Base, ConstantInt::get(I32, 0xffff0000)),
                     B.CreateZExt(Offset, I32));
      GEP->replaceAllUsesWith(B.CreateIntToPtr(Encoded, GEP->getType()));
      GEP->eraseFromParent();
    }
    return !GEPs.empty();
  }
};

char IA16LowerFarGEPPass::ID = 0;

// A huge GEP uses a 32-bit *linear* index, but its pointer representation is
// segment:offset.  Generic SelectionDAG expansion adds the index to that
// representation as an integer, which does not normalize across paragraphs.
class IA16LowerHugePointerPass final : public FunctionPass {
  // Keep paragraph carry in i16, avoiding a reconstruct/split of the full
  // physical address at O0. The encoded result is unchanged modulo 20 bits.
  static Value *normalizeEncoding(IRBuilder<> &B, Value *Bits,
                                  Value *ByteOffset = nullptr) {
    Type *I16 = B.getInt16Ty();
    Type *I32 = B.getInt32Ty();
    Value *Offset = B.CreateAnd(Bits, 0xffff);
    if (ByteOffset)
      Offset = B.CreateAdd(Offset, ByteOffset);
    Value *Segment = B.CreateTrunc(B.CreateLShr(Bits, 16), I16);
    Value *Carry = B.CreateTrunc(B.CreateLShr(Offset, 4), I16);
    Segment = B.CreateAdd(Segment, Carry);
    return B.CreateOr(B.CreateShl(B.CreateZExt(Segment, I32), 16),
                      B.CreateAnd(Offset, 15));
  }

  static Value *materializeHugePointerOperation(Value *V, Instruction &Before) {
    auto *C = dyn_cast<Constant>(V);
    if (!C || !containsHugePointerOperation(C))
      return V;
    if (auto *CE = dyn_cast<ConstantExpr>(C)) {
      Instruction *Expanded = CE->getAsInstruction();
      for (unsigned I = 0; I < Expanded->getNumOperands(); ++I)
        Expanded->setOperand(I, materializeHugePointerOperation(
                                    Expanded->getOperand(I), Before));
      Expanded->insertBefore(Before.getIterator());
      return Expanded;
    }
    if (isa<ConstantStruct, ConstantArray>(C)) {
      IRBuilder<> B(&Before);
      Value *Aggregate = UndefValue::get(C->getType());
      for (unsigned I = 0; I < C->getNumOperands(); ++I)
        Aggregate = B.CreateInsertValue(
            Aggregate,
            materializeHugePointerOperation(C->getOperand(I), Before), {I});
      return Aggregate;
    }
    if (isa<ConstantVector>(C)) {
      IRBuilder<> B(&Before);
      Value *Vector = UndefValue::get(C->getType());
      for (unsigned I = 0; I < C->getNumOperands(); ++I)
        Vector = B.CreateInsertElement(
            Vector, materializeHugePointerOperation(C->getOperand(I), Before),
            I);
      return Vector;
    }
    report_fatal_error("unsupported IA-16 huge pointer constant wrapper");
  }

public:
  static char ID;
  IA16LowerHugePointerPass() : FunctionPass(ID) {}

  bool runOnFunction(Function &F) override {
    if (F.getParent()->getTargetABIFromMD() == "huge-pm")
      return false;
    // Constant expressions can hide a huge GEP beneath ptrtoint or another
    // cast. Materialize the complete path before selecting instructions.
    SmallVector<Instruction *> Original;
    for (BasicBlock &BB : F)
      for (Instruction &I : BB)
        Original.push_back(&I);
    for (Instruction *I : Original)
      for (unsigned Operand = 0; Operand < I->getNumOperands(); ++Operand)
        if (auto *Phi = dyn_cast<PHINode>(I))
          Phi->setIncomingValue(
              Operand, materializeHugePointerOperation(
                           Phi->getIncomingValue(Operand),
                           *Phi->getIncomingBlock(Operand)->getTerminator()));
        else
          I->setOperand(Operand, materializeHugePointerOperation(
                                     I->getOperand(Operand), *I));

    SmallVector<IntToPtrInst *> Constructors;
    SmallVector<GetElementPtrInst *> GEPs;
    for (BasicBlock &BB : F)
      for (Instruction &I : BB) {
        if (auto *Cast = dyn_cast<IntToPtrInst>(&I);
            Cast && Cast->getAddressSpace() == 2)
          Constructors.push_back(Cast);
        if (auto *GEP = dyn_cast<GetElementPtrInst>(&I);
            GEP && GEP->getPointerAddressSpace() == 2) {
          if (GEP->getType()->isVectorTy())
            report_fatal_error("unsupported IA-16 vector huge GEP");
          GEPs.push_back(GEP);
        }
      }

    if (!GEPs.empty())
      if (auto *Mode = mdconst::extract_or_null<ConstantInt>(
              F.getParent()->getModuleFlag("ia16-protected-mode"));
          Mode && !Mode->isZero())
        report_fatal_error(
            "IA-16 huge pointer arithmetic is unsupported in protected mode");

    const DataLayout &DL = F.getParent()->getDataLayout();
    Type *I32 = Type::getInt32Ty(F.getContext());
    for (IntToPtrInst *Cast : Constructors) {
      // Clang and lowered GEPs already produce canonical encodings. Avoid
      // repeating normalization when the offset's upper twelve bits are zero.
      Value *Bits = Cast->getOperand(0);
      KnownBits Known = computeKnownBits(Bits, DL);
      APInt OffsetMask(Known.getBitWidth(), 0xfff0);
      if ((Known.Zero & OffsetMask) == OffsetMask)
        continue;
      IRBuilder<> B(Cast);
      Bits = B.CreateZExtOrTrunc(Bits, I32);
      Value *Normalized = normalizeEncoding(B, Bits);
      Cast->replaceAllUsesWith(B.CreateIntToPtr(Normalized, Cast->getType()));
      Cast->eraseFromParent();
    }
    for (GetElementPtrInst *GEP : GEPs) {
      SmallMapVector<Value *, APInt, 4> Variables;
      APInt Constant(32, 0);
      if (!GEP->collectOffset(DL, 32, Variables, Constant))
        report_fatal_error("unsupported IA-16 huge GEP index");
      IRBuilder<> B(GEP);
      Value *Base = B.CreatePtrToInt(GEP->getPointerOperand(), I32);
      Value *ByteOffset = ConstantInt::get(I32, Constant);
      for (const auto &[Index, Scale] : Variables) {
        Value *Term = B.CreateIntCast(Index, I32, true);
        ByteOffset = B.CreateAdd(
            ByteOffset, B.CreateMul(Term, ConstantInt::get(I32, Scale)));
      }
      Value *Normalized = normalizeEncoding(B, Base, ByteOffset);
      GEP->replaceAllUsesWith(B.CreateIntToPtr(Normalized, GEP->getType()));
      GEP->eraseFromParent();
    }
    return !GEPs.empty() || !Constructors.empty();
  }
};

char IA16LowerHugePointerPass::ID = 0;

// The generic DAG varargs expansion assumes an AS0 cursor. ABI0.6 stores
// an AS2 logical cursor independently of the address space of its container.
// Expand to ordinary typed IR before DAG type legalization; introducing i32
// cursors after legalizing a near container would introduce illegal DAG types.
class IA16LowerProtectedVarArgsPass final : public FunctionPass {
public:
  static char ID;
  IA16LowerProtectedVarArgsPass() : FunctionPass(ID) {}
  StringRef getPassName() const override {
    return "IA16 protected huge varargs";
  }
  bool runOnFunction(Function &F) override {
    if (!isIA16ProtectedHuge(*F.getParent()))
      return false;
    SmallVector<Instruction *, 8> Work;
    for (BasicBlock &BB : F)
      for (Instruction &I : BB)
        if (isa<VAArgInst>(I) ||
            (isa<IntrinsicInst>(I) &&
             cast<IntrinsicInst>(I).getIntrinsicID() == Intrinsic::vacopy))
          Work.push_back(&I);
    Type *CursorTy = PointerType::get(F.getContext(), 2);
    const DataLayout &DL = F.getParent()->getDataLayout();
    for (Instruction *I : Work) {
      IRBuilder<> B(I);
      if (auto *Copy = dyn_cast<IntrinsicInst>(I)) {
        Value *Cursor =
            B.CreateAlignedLoad(CursorTy, Copy->getArgOperand(1), Align(2));
        B.CreateAlignedStore(Cursor, Copy->getArgOperand(0), Align(2));
      } else {
        Value *Storage = I->getOperand(0);
        Value *Cursor = B.CreateAlignedLoad(CursorTy, Storage, Align(2));
        TypeSize Size = DL.getTypeAllocSize(I->getType());
        if (Size.isScalable() || Size.getFixedValue() > 32767)
          report_fatal_error("IA16 protected huge variadic argument exceeds "
                             "its stack object bound");
        uint64_t Bytes = alignTo(Size.getFixedValue(), uint64_t(2));
        Value *Next = B.CreateGEP(B.getInt8Ty(), Cursor,
                                  B.getInt32(static_cast<uint32_t>(Bytes)));
        B.CreateAlignedStore(Next, Storage, Align(2));
        Value *Arg = B.CreateAlignedLoad(I->getType(), Cursor, Align(2));
        I->replaceAllUsesWith(Arg);
      }
      I->eraseFromParent();
    }
    return !Work.empty();
  }
};
char IA16LowerProtectedVarArgsPass::ID = 0;

class IA16PassConfig final : public TargetPassConfig {
public:
  IA16PassConfig(IA16TargetMachine &TM, PassManagerBase &PM)
      : TargetPassConfig(TM, PM) {}

  IA16TargetMachine &getIA16TargetMachine() const {
    return getTM<IA16TargetMachine>();
  }

  void addIRPasses() override {
    TargetPassConfig::addIRPasses();
    addPass(new IA16LowerProtectedVarArgsPass());
    addPass(new IA16RejectHugeGlobalGEPPass());
    addPass(new IA16LowerFarGEPPass());
    addPass(new IA16LowerHugePointerPass());
  }

  bool addInstSelector() override {
    addPass(createIA16ISelDag(getIA16TargetMachine(), getOptLevel()));
    return false;
  }

  void addPreEmitPass() override { addPass(&BranchRelaxationPassID); }
};
} // end anonymous namespace

TargetPassConfig *IA16TargetMachine::createPassConfig(PassManagerBase &PM) {
  return new IA16PassConfig(*this, PM);
}
