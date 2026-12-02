//===----------------------------------------------------------------------===//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#include "IA16TargetMachine.h"
#include "llvm/Analysis/TargetTransformInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineModuleInfo.h"
#include "llvm/CodeGen/TargetSchedule.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/TargetRegistry.h"
#include "gtest/gtest.h"
#include <utility>

using namespace llvm;

extern "C" void LLVMInitializeIA16TargetInfo();
extern "C" void LLVMInitializeIA16Target();
extern "C" void LLVMInitializeIA16TargetMC();

namespace {
class IA16SubtargetTest : public testing::Test {
protected:
  LLVMContext Context;
  Module M{"test", Context};
  std::unique_ptr<IA16TargetMachine> TM;

  void SetUp() override {
    LLVMInitializeIA16TargetInfo();
    LLVMInitializeIA16Target();
    LLVMInitializeIA16TargetMC();
    Triple TT("ia16-unknown-none-elf");
    std::string Error;
    const Target *T = TargetRegistry::lookupTarget("", TT, Error);
    ASSERT_NE(T, nullptr) << Error;
    TM.reset(static_cast<IA16TargetMachine *>(
        T->createTargetMachine(TT, "i8086", "", TargetOptions(), std::nullopt,
                               std::nullopt, CodeGenOptLevel::Default)));
  }

  Function &function(StringRef CPU = "", StringRef Tune = "",
                     std::optional<StringRef> FS = std::nullopt) {
    auto *F =
        Function::Create(FunctionType::get(Type::getVoidTy(Context), false),
                         GlobalValue::ExternalLinkage, 0, "f", &M);
    if (!CPU.empty())
      F->addFnAttr("target-cpu", CPU);
    if (!Tune.empty())
      F->addFnAttr("tune-cpu", Tune);
    if (FS)
      F->addFnAttr("target-features", *FS);
    return *F;
  }
};

TEST_F(IA16SubtargetTest, DefaultsAndCacheIdentity) {
  const auto *Default = TM->getSubtargetImpl(function());
  EXPECT_EQ(Default->getCPU(), "i8086");
  EXPECT_EQ(Default->getTuneCPU(), "i8086");
  EXPECT_EQ(Default, TM->getSubtargetImpl(function("i8086", "i8086")));
  const auto *Tuned = TM->getSubtargetImpl(function("i8086", "i80286"));
  EXPECT_NE(Default, Tuned);
  EXPECT_EQ(Tuned->getCPU(), "i8086");
  EXPECT_EQ(Tuned->getTuneCPU(), "i80286");
  EXPECT_EQ(Tuned, TM->getSubtargetImpl(function("i8086", "i80286")));
  const auto *Arch = TM->getSubtargetImpl(function("i80186"));
  EXPECT_EQ(Arch->getCPU(), "i80186");
  EXPECT_EQ(Arch->getTuneCPU(), "i80186");
  const auto *Alias = TM->getSubtargetImpl(function("i286", "i186"));
  EXPECT_TRUE(Alias->is286());
  EXPECT_EQ(Alias->getTuneCPU(), "i186");
  const auto &Model186 =
      TM->getSubtargetImpl(function("i8086", "i80186"))->getSchedModel();
  const auto &Model188 =
      TM->getSubtargetImpl(function("i8086", "i80188"))->getSchedModel();
  EXPECT_EQ(&Alias->getSchedModel(), &Model186);
  EXPECT_NE(&Model186, &Model188);
  EXPECT_NE(&Model186, &Default->getSchedModel());
  EXPECT_NE(&Model188, &Tuned->getSchedModel());
  EXPECT_EQ(&TM->getSubtargetImpl(function("i8086", "i286"))->getSchedModel(),
            &Tuned->getSchedModel());
  EXPECT_NE(&Tuned->getSchedModel(), &Model186);
  EXPECT_NE(&Tuned->getSchedModel(), &Default->getSchedModel());
  EXPECT_EQ(Default, TM->getSubtargetImpl(function()));
}

TEST_F(IA16SubtargetTest, IntegerTTIAndNoVectorRegisters) {
  M.setDataLayout(TM->createDataLayout());
  auto TTI = TM->getTargetTransformInfo(function());
  using T = TargetTransformInfo;
  EXPECT_EQ(TTI.getRegisterBitWidth(T::RGK_Scalar), TypeSize::getFixed(16));
  EXPECT_EQ(TTI.getRegisterBitWidth(T::RGK_FixedWidthVector),
            TypeSize::getFixed(0));
  EXPECT_EQ(TTI.getRegisterBitWidth(T::RGK_ScalableVector),
            TypeSize::getFixed(0));
  EXPECT_EQ(TTI.getNumberOfRegisters(TTI.getRegisterClassForType(true)), 0u);
  EXPECT_EQ(TTI.getNumberOfRegisters(TTI.getRegisterClassForType(false)), 4u);
  auto *I16 = Type::getInt16Ty(Context);
  auto *I32 = Type::getInt32Ty(Context);
  // Queries without operands or an instruction context must work.
  EXPECT_EQ(TTI.getArithmeticInstrCost(Instruction::Add, I32, T::TCK_CodeSize),
            2);
  EXPECT_EQ(TTI.getArithmeticInstrCost(Instruction::Shl, I16, T::TCK_CodeSize),
            2);
  EXPECT_EQ(
      TTI.getArithmeticInstrCost(Instruction::Shl, I32, T::TCK_SizeAndLatency),
      20);
  auto *Fixed = FixedVectorType::get(I16, 4);
  EXPECT_GE(TTI.getArithmeticInstrCost(Instruction::Add, Fixed,
                                       T::TCK_RecipThroughput)
                .getValue(),
            4);
  auto *Scalable = ScalableVectorType::get(I16, 4);
  EXPECT_FALSE(
      TTI.getArithmeticInstrCost(Instruction::Add, Scalable, T::TCK_CodeSize)
          .isValid());
  auto NewTTI = TM->getTargetTransformInfo(function("i80186", "i8086"));
  EXPECT_GT(
      TTI.getArithmeticInstrCost(Instruction::SDiv, I16, T::TCK_CodeSize)
          .getValue(),
      NewTTI.getArithmeticInstrCost(Instruction::SDiv, I16, T::TCK_CodeSize)
          .getValue());
}

TEST_F(IA16SubtargetTest, MemoryAndCallTTIWithoutContext) {
  M.setDataLayout(TM->createDataLayout());
  auto TTI = TM->getTargetTransformInfo(function());
  using T = TargetTransformInfo;
  auto *I16 = Type::getInt16Ty(Context);
  auto *Void = Type::getVoidTy(Context);
  auto *FarPtr = PointerType::get(Context, 1);
  EXPECT_EQ(
      TTI.getMemoryOpCost(Instruction::Load, I16, Align(2), 0, T::TCK_CodeSize),
      1);
  EXPECT_EQ(
      TTI.getMemoryOpCost(Instruction::Load, I16, Align(1), 3, T::TCK_CodeSize),
      11);
  EXPECT_EQ(TTI.getMemoryOpCost(Instruction::Load, FarPtr, Align(2), 0,
                                T::TCK_CodeSize),
            4);
  EXPECT_EQ(
      TTI.getMemoryOpCost(Instruction::Load, I16, Align(1), 1, T::TCK_CodeSize),
      4);
  auto *Fixed = FixedVectorType::get(I16, 4);
  EXPECT_GE(TTI.getMemoryOpCost(Instruction::Load, Fixed, Align(2), 1,
                                T::TCK_CodeSize)
                .getValue(),
            16);
  auto *Scalable = ScalableVectorType::get(I16, 4);
  EXPECT_FALSE(TTI.getMemoryOpCost(Instruction::Load, Scalable, Align(2), 0,
                                   T::TCK_CodeSize)
                   .isValid());
  EXPECT_EQ(TTI.getCallInstrCost(nullptr, Void, {}, T::TCK_CodeSize), 3);
  auto *Callee =
      Function::Create(FunctionType::get(I16, {I16}, false),
                       GlobalValue::ExternalLinkage, 4, "callee", &M);
  EXPECT_EQ(TTI.getCallInstrCost(Callee, I16, {I16}, T::TCK_CodeSize), 3);
  Callee->setCallingConv(CallingConv::X86_StdCall);
  EXPECT_EQ(TTI.getCallInstrCost(Callee, I16, {I16}, T::TCK_CodeSize), 2);
  EXPECT_EQ(TTI.getCFInstrCost(Instruction::Ret, T::TCK_CodeSize), 1);
  auto *I32 = Type::getInt32Ty(Context);
  auto *Global = new GlobalVariable(M, I32, false, GlobalValue::ExternalLinkage,
                                    ConstantInt::get(I32, 0), "global");
  auto *Generic = UndefValue::get(PointerType::get(Context, 0));
  IRBuilder<> MemoryBuilder(BasicBlock::Create(Context, "entry", &function()));
  auto *Load = MemoryBuilder.CreateAlignedLoad(I32, Generic, Align(2));
  auto *Store = MemoryBuilder.CreateAlignedStore(ConstantInt::get(I32, 0),
                                                 Global, Align(2));
  SmallVector<const Value *, 4> MemoryOps(Load->operand_values());
  EXPECT_EQ(TTI.getInstructionCost(Load, MemoryOps, T::TCK_CodeSize), 4);
  MemoryOps[LoadInst::getPointerOperandIndex()] = Global;
  EXPECT_EQ(TTI.getInstructionCost(Load, MemoryOps, T::TCK_CodeSize), 2);
  MemoryOps.assign(Store->op_begin(), Store->op_end());
  EXPECT_EQ(TTI.getInstructionCost(Store, MemoryOps, T::TCK_CodeSize), 2);
  MemoryOps[StoreInst::getPointerOperandIndex()] = Generic;
  EXPECT_EQ(TTI.getInstructionCost(Store, MemoryOps, T::TCK_CodeSize), 4);
  auto *Float = Type::getFloatTy(Context);
  auto *Double = Type::getDoubleTy(Context);
  EXPECT_EQ(
      TTI.getArithmeticInstrCost(Instruction::FAdd, Float, T::TCK_CodeSize), 6);
  EXPECT_EQ(
      TTI.getArithmeticInstrCost(Instruction::FAdd, Double, T::TCK_CodeSize),
      16);
  EXPECT_EQ(TTI.getCastInstrCost(Instruction::FPToSI, I32, Double,
                                 T::CastContextHint::None, T::TCK_CodeSize),
            6);
  Triple TT("ia16-unknown-none-elf");
  std::string Error;
  const Target *Target = TargetRegistry::lookupTarget("", TT, Error);
  ASSERT_NE(Target, nullptr);
  TM.reset(static_cast<IA16TargetMachine *>(Target->createTargetMachine(
      TT, "i8086", "", TargetOptions(), std::nullopt, CodeModel::Tiny,
      CodeGenOptLevel::Default)));
  Callee->setCallingConv(CallingConv::C);
  auto *FarCallee =
      Function::Create(FunctionType::get(Void, false),
                       GlobalValue::ExternalLinkage, 5, "far_callee", &M);
  IRBuilder<> B(BasicBlock::Create(Context, "entry", &function()));
  auto *Indirect = B.CreateCall(FarCallee->getFunctionType(),
                                UndefValue::get(FarCallee->getType()));
  auto *Direct = B.CreateCall(FarCallee);
  SmallVector<const Value *, 4> Ops(Indirect->operand_values());
  EXPECT_EQ(TM->getTargetTransformInfo(function())
                .getInstructionCost(Indirect, Ops, T::TCK_CodeSize),
            3);
  Ops[Indirect->getCalledOperandUse().getOperandNo()] = FarCallee;
  EXPECT_EQ(TM->getTargetTransformInfo(function())
                .getInstructionCost(Indirect, Ops, T::TCK_CodeSize),
            2); // tiny PUSH CS + CALL
  Ops.assign(Direct->op_begin(), Direct->op_end());
  Ops[Direct->getCalledOperandUse().getOperandNo()] =
      UndefValue::get(FarCallee->getType());
  EXPECT_EQ(TM->getTargetTransformInfo(function())
                .getInstructionCost(Direct, Ops, T::TCK_CodeSize),
            3);
  auto TinyTTI = TM->getTargetTransformInfo(function());
  auto TinyByteTTI = TM->getTargetTransformInfo(function("i8086", "i8088"));
  EXPECT_EQ(
      TinyByteTTI.getCallInstrCost(FarCallee, Void, {}, T::TCK_RecipThroughput),
      TinyTTI.getCallInstrCost(FarCallee, Void, {}, T::TCK_RecipThroughput) +
          2);
  EXPECT_EQ(TinyTTI.getCallInstrCost(FarCallee, Void, {}, T::TCK_CodeSize), 2);
  TM.reset(static_cast<IA16TargetMachine *>(Target->createTargetMachine(
      TT, "i8086", "", TargetOptions(), std::nullopt, CodeModel::Medium,
      CodeGenOptLevel::Default)));
  auto FarTTI = TM->getTargetTransformInfo(function());
  EXPECT_EQ(FarTTI.getArithmeticInstrCost(Instruction::UDiv, I32,
                                          T::TCK_RecipThroughput),
            26);
  EXPECT_EQ(FarTTI.getArithmeticInstrCost(Instruction::FAdd, Float,
                                          T::TCK_RecipThroughput),
            26);
}

TEST_F(IA16SubtargetTest, TuningPreservesArchitecture) {
  const StringRef CPUs[] = {"i8086", "i8088", "i80186", "i80188", "i80286"};
  for (StringRef CPU : CPUs) {
    const auto *Base = TM->getSubtargetImpl(function(CPU));
    for (StringRef Tune : CPUs) {
      const auto *ST = TM->getSubtargetImpl(function(CPU, Tune));
      EXPECT_EQ(ST->getTuneCPU(), Tune);
      EXPECT_EQ(ST->getCPUKind(), Base->getCPUKind());
      EXPECT_EQ(ST->getFeatureBits(), Base->getFeatureBits());
      EXPECT_EQ(ST->is186OrLater(), Base->is186OrLater());
    }
  }
}

TEST_F(IA16SubtargetTest, FeaturesAndModuleMode) {
  const auto *Real = TM->getSubtargetImpl(function("i80286", "i8086", ""));
  M.addModuleFlag(Module::Error, "ia16-protected-mode", 1);
  const auto *Protected = TM->getSubtargetImpl(function("i80286", "i8086"));
  EXPECT_NE(Real, Protected);
  EXPECT_FALSE(Real->isProtectedMode());
  EXPECT_TRUE(Protected->isProtectedMode());
  EXPECT_EQ(Protected, TM->getSubtargetImpl(
                           function("i80286", "i8086", "+protected-mode")));
  EXPECT_EQ(Protected->getTuneCPU(), "i8086");
}

TEST_F(IA16SubtargetTest, TargetFeatureFallbackAndReplacement) {
  Triple TT("ia16-unknown-none-elf");
  std::string Error;
  const Target *T = TargetRegistry::lookupTarget("", TT, Error);
  TM.reset(static_cast<IA16TargetMachine *>(T->createTargetMachine(
      TT, "i80286", "+protected-mode", TargetOptions(), std::nullopt,
      std::nullopt, CodeGenOptLevel::Default)));
  EXPECT_TRUE(TM->getSubtargetImpl(function())->isProtectedMode());
  EXPECT_FALSE(TM->getSubtargetImpl(function("", "", ""))->isProtectedMode());
  EXPECT_FALSE(TM->getSubtargetImpl(function("", "", "-protected-mode"))
                   ->isProtectedMode());
  TM->reset();
  EXPECT_TRUE(TM->getSubtargetImpl(function())->isProtectedMode());
}
TEST_F(IA16SubtargetTest, SharedHardwareModeAndAllocationOrder) {
  M.setDataLayout(TM->createDataLayout());
  M.setTargetTriple(TM->getTargetTriple());
  Function &F = function();
  const auto *ST = TM->getSubtargetImpl(F);
  EXPECT_EQ(
      ST->getHwModeSet(),
      static_cast<unsigned>(X86GenSubtargetInfo::X86HwModeBits::X86_IA16));
  EXPECT_NE(ST->getHwMode(), 0u);
  MCContext Ctx(TM->getTargetTriple(), TM->getMCAsmInfo(),
                TM->getMCRegisterInfo(), TM->getMCSubtargetInfo());
  MachineFunction MF(F, *TM, *ST, Ctx, 0);
  const auto *RI = ST->getRegisterInfo();
  for (const TargetRegisterClass &RC : RI->regclasses())
    EXPECT_EQ(RI->getRawAllocationOrder(RC, MF), RC.getRegisters());
}
} // namespace

TEST_F(IA16SubtargetTest, HistoricalSchedulingDescriptions) {
  M.setDataLayout(TM->createDataLayout());
  struct Work {
    unsigned Opcode;
    unsigned Base;
    unsigned Words;
  };
  const Work Cases[] = {{X86::ADD16rr, 1, 0},
                        {X86::ADD16ri, 1, 0},
                        {X86::SUB16ri, 1, 0},
                        {X86::ADC16rr, 1, 0},
                        {X86::MUL16r, 4, 0},
                        {X86::IDIV16r, 8, 0},
                        {X86::SHL16r1, 1, 0},
                        {X86::SHL16rCL, 5, 0},
                        {X86::MOV8rm, 2, 0},
                        {X86::MOV8mr, 2, 0},
                        {X86::MOV16rm, 2, 1},
                        {X86::MOV16mr, 2, 1},
                        {X86::PUSH16r, 2, 1},
                        {X86::POP16r, 2, 1},
                        {X86::IA16_PUSH16r, 2, 1},
                        {X86::IA16_POP16r, 2, 1},
                        {X86::PUSHES16, 2, 1},
                        {X86::POPES16, 2, 1},
                        {X86::MOV16sr, 1, 0},
                        {X86::IA16_CALLpcrel16, 4, 1},
                        {X86::IA16_CALL16r, 4, 1},
                        {X86::IA16_FARCALL, 8, 2},
                        {X86::IA16_FARCALLtiny, 8, 2},
                        {X86::IA16_FARCALL16m, 10, 4},
                        {X86::RET16, 2, 1},
                        {X86::LRET16, 4, 2},
                        {X86::IRET16, 12, 3},
                        {X86::IA16_FARLOAD8, 7, 2},
                        {X86::IA16_FARSTORE8, 7, 2},
                        {X86::IA16_FARLOAD16, 7, 3},
                        {X86::IA16_FARSTORE16, 7, 3},
                        {X86::IA16_ZEXT8_16, 2, 0},
                        {X86::IA16_TRUNC16_8, 1, 0},
                        {X86::IA16_TCRETURN, 1, 0}};
  for (StringRef CPU : {"i8086", "i8088", "i80186", "i80188", "i80286"}) {
    for (StringRef Tune : {"i8086", "i8088", "i80186", "i80188"}) {
      const bool ByteBus = Tune == "i8088" || Tune == "i80188";
      const bool Immediate = Tune == "i80186" || Tune == "i80188";
      auto &F = function(CPU, Tune);
      const auto *ST = TM->getSubtargetImpl(F);
      MachineModuleInfo MMI(TM.get());
      auto &MF = MMI.getOrCreateMachineFunction(F);
      EXPECT_EQ(ST->getCPUKind(), IA16::parseCPU(CPU));
      EXPECT_EQ(ST->getTuneCPUKind(), IA16::parseCPU(Tune));
      EXPECT_EQ(ST->is186OrLater(), CPU != "i8086" && CPU != "i8088");
      const auto &Model = ST->getSchedModel();
      EXPECT_EQ(Model.IssueWidth, 1u);
      EXPECT_EQ(Model.MicroOpBufferSize, 0u);
      EXPECT_EQ(Model.LoopMicroOpBufferSize, 0u);
      EXPECT_FALSE(Model.CompleteModel);
      EXPECT_FALSE(ST->enableMachineScheduler());
      EXPECT_FALSE(ST->enablePostRAScheduler());
      TargetSchedModel Schedule;
      Schedule.init(ST);
      for (const auto &W : Cases) {
        SCOPED_TRACE(ST->getInstrInfo()->getName(W.Opcode).str());
        unsigned Class = ST->getInstrInfo()->get(W.Opcode).getSchedClass();
        const auto *Desc = Model.getSchedClassDesc(Class);
        ASSERT_TRUE(Desc->isValid());
        ASSERT_FALSE(Desc->isVariant());
        const unsigned Expected = W.Base + (ByteBus ? W.Words : 0);
        EXPECT_DOUBLE_EQ(Schedule.computeReciprocalThroughput(W.Opcode),
                         Expected);
        EXPECT_EQ(Schedule.computeInstrLatency(W.Opcode),
                  Desc->NumWriteLatencyEntries ? Expected : 0u);
      }
      EXPECT_EQ(Schedule.computeInstrLatency(X86::MOV16rm), ByteBus ? 3u : 2u);
      EXPECT_EQ(Schedule.computeInstrLatency(X86::MUL16r), 4u);
      const Work ImmediateCases[] = {
          {X86::SHL8ri, 2, 0},    {X86::SHL16ri, 2, 0},  {X86::SHR8ri, 2, 0},
          {X86::SHR16ri, 2, 0},   {X86::SAR8ri, 2, 0},   {X86::SAR16ri, 2, 0},
          {X86::PUSH16i, 2, 1},   {X86::PUSH16i8, 2, 1}, {X86::IMUL16rri, 4, 0},
          {X86::IMUL16rri8, 4, 0}};
      for (const auto &W : ImmediateCases) {
        SCOPED_TRACE(ST->getInstrInfo()->getName(W.Opcode).str());
        const auto *Desc = Model.getSchedClassDesc(
            ST->getInstrInfo()->get(W.Opcode).getSchedClass());
        EXPECT_EQ(Desc->isValid(), Immediate);
        const unsigned Expected = Immediate ? W.Base + ByteBus * W.Words : 0;
        EXPECT_DOUBLE_EQ(Schedule.computeReciprocalThroughput(W.Opcode),
                         Expected);
        EXPECT_EQ(Schedule.computeInstrLatency(W.Opcode),
                  Desc->NumWriteLatencyEntries ? Expected : 0u);
      }
      // Incomplete coverage is explicit, including newer legal instructions
      // selected with an older tune. These are not zero-cost qualified opcodes.
      for (unsigned Opcode : {X86::ADD32rr, X86::ENTER, X86::PUSHA16, X86::INSW,
                              X86::PUSHDS16, X86::POPDS16}) {
        EXPECT_FALSE(Model
                         .getSchedClassDesc(
                             ST->getInstrInfo()->get(Opcode).getSchedClass())
                         ->isValid());
        EXPECT_DOUBLE_EQ(Schedule.computeReciprocalThroughput(Opcode), 0.0);
        EXPECT_EQ(Schedule.computeInstrLatency(Opcode), 0u);
        // MachineInstr has a generic fallback, not a universally
        // conservative estimate of an unsupported instruction.
        auto *MI =
            MF.CreateMachineInstr(ST->getInstrInfo()->get(Opcode), DebugLoc());
        EXPECT_GE(Schedule.computeInstrLatency(MI), 1u);
      }
    }
  }
}

TEST_F(IA16SubtargetTest, TuningCostsFollowTrafficAndPreserveSize) {
  M.setDataLayout(TM->createDataLayout());
  using T = TargetTransformInfo;
  auto *I8 = Type::getInt8Ty(Context);
  auto *I16 = Type::getInt16Ty(Context);
  auto *I64 = Type::getInt64Ty(Context);
  auto *Void = Type::getVoidTy(Context);
  auto *Near = Function::Create(FunctionType::get(Void, {I16}, false),
                                GlobalValue::ExternalLinkage, 4, "near", &M);
  auto *Far = Function::Create(FunctionType::get(Void, {}, false),
                               GlobalValue::ExternalLinkage, 5, "far", &M);
  for (StringRef CPU : {"i8086", "i8088", "i80186", "i80188", "i80286"}) {
    for (const auto &Tunes :
         {std::pair{"i8086", "i8088"}, std::pair{"i80186", "i80188"}}) {
      auto A = TM->getTargetTransformInfo(function(CPU, Tunes.first));
      auto B = TM->getTargetTransformInfo(function(CPU, Tunes.second));
      for (auto Kind : {T::TCK_CodeSize, T::TCK_Latency, T::TCK_RecipThroughput,
                        T::TCK_SizeAndLatency}) {
        const auto P = Kind == T::TCK_CodeSize ? 0 : 1;
        for (unsigned AS : {0u, 1u, 3u}) {
          for (auto Opcode : {Instruction::Load, Instruction::Store}) {
            EXPECT_EQ(B.getMemoryOpCost(Opcode, I8, Align(1), AS, Kind),
                      A.getMemoryOpCost(Opcode, I8, Align(1), AS, Kind) +
                          (AS == 1 ? 2 * P : 0));
            EXPECT_EQ(B.getMemoryOpCost(Opcode, I16, Align(2), AS, Kind),
                      A.getMemoryOpCost(Opcode, I16, Align(2), AS, Kind) +
                          (AS == 1 ? 3 * P : P));
          }
        }
        EXPECT_EQ(B.getMemoryOpCost(Instruction::Load, I16, Align(1), 0, Kind),
                  A.getMemoryOpCost(Instruction::Load, I16, Align(1), 0, Kind));
        EXPECT_EQ(B.getArithmeticInstrCost(Instruction::Add, I16, Kind),
                  A.getArithmeticInstrCost(Instruction::Add, I16, Kind));
        EXPECT_EQ(B.getCallInstrCost(Near, Void, {I16}, Kind),
                  A.getCallInstrCost(Near, Void, {I16}, Kind) + 2 * P);
        EXPECT_EQ(B.getCallInstrCost(Far, Void, {}, Kind),
                  A.getCallInstrCost(Far, Void, {}, Kind) + 2 * P);
        EXPECT_EQ(B.getCallInstrCost(nullptr, Void, {}, Kind),
                  A.getCallInstrCost(nullptr, Void, {}, Kind) + 6 * P);
        // Nine pushed words (including the hidden pointer), near return
        // address, and four result reloads. Helper body traffic is not
        // duplicated here.
        EXPECT_EQ(B.getArithmeticInstrCost(Instruction::FAdd,
                                           Type::getDoubleTy(Context), Kind),
                  A.getArithmeticInstrCost(Instruction::FAdd,
                                           Type::getDoubleTy(Context), Kind) +
                      14 * P);
        EXPECT_EQ(B.getCFInstrCost(Instruction::Ret, Kind),
                  A.getCFInstrCost(Instruction::Ret, Kind) + P);
        if (Kind == T::TCK_CodeSize)
          EXPECT_EQ(B.getArithmeticInstrCost(Instruction::Mul, I64, Kind),
                    A.getArithmeticInstrCost(Instruction::Mul, I64, Kind));
      }
    }
  }
}

TEST_F(IA16SubtargetTest, ProtectedSchedulingAndReturns) {
  M.setDataLayout(TM->createDataLayout());
  struct Work {
    unsigned Opcode;
    unsigned Real;
    unsigned Protected;
  };
  const Work Cases[] = {{X86::MOV16sr, 1, 3},
                        {X86::MOV16rs, 1, 1},
                        {X86::PUSHES16, 2, 2},
                        {X86::POPES16, 2, 4},
                        {X86::PUSHDS16, 2, 2},
                        {X86::POPDS16, 2, 4},
                        {X86::IA16_DATA_SELECTOR, 1, 1},
                        {X86::CLD, 1, 1},
                        {X86::IA16_FARLOAD8, 7, 11},
                        {X86::IA16_FARSTORE8, 7, 11},
                        {X86::IA16_FARLOAD16, 7, 11},
                        {X86::IA16_FARSTORE16, 7, 11},
                        {X86::IA16_FARCALL, 8, 12},
                        {X86::FARCALL16i, 8, 12},
                        {X86::IA16_FARCALLtiny, 8, 8},
                        {X86::IA16_FARCALL16m, 10, 14},
                        {X86::FARCALL16m, 10, 14},
                        {X86::LRET16, 4, 8},
                        {X86::LRETI16, 4, 8},
                        {X86::IRET16, 12, 16},
                        {X86::IA16_CALLpcrel16, 4, 4},
                        {X86::RET16, 2, 2},
                        {X86::SHL8ri, 2, 2},
                        {X86::SHL16ri, 2, 2},
                        {X86::SHR8ri, 2, 2},
                        {X86::SHR16ri, 2, 2},
                        {X86::SAR8ri, 2, 2},
                        {X86::SAR16ri, 2, 2},
                        {X86::IMUL16rri, 4, 4},
                        {X86::IMUL16rri8, 4, 4},
                        {X86::PUSH16i, 2, 2},
                        {X86::PUSH16i8, 2, 2},
                        {X86::MOV16rm, 2, 2},
                        {X86::IDIV16r, 8, 8}};
  for (StringRef CPU : {"i8086", "i8088", "i80186", "i80188", "i80286"}) {
    for (bool Protected : {false, true}) {
      if (Protected && CPU != "i80286")
        continue;
      auto &F = function(CPU, "i80286",
                         Protected ? "+protected-mode" : "-protected-mode");
      const auto *ST = TM->getSubtargetImpl(F);
      const auto &Model = ST->getSchedModel();
      EXPECT_FALSE(Model.CompleteModel);
      EXPECT_FALSE(ST->enableMachineScheduler());
      EXPECT_FALSE(ST->enablePostRAScheduler());
      MachineModuleInfo MMI(TM.get());
      auto &MF = MMI.getOrCreateMachineFunction(F);
      TargetSchedModel Schedule;
      Schedule.init(ST);
      for (const auto &W : Cases) {
        SCOPED_TRACE(ST->getInstrInfo()->getName(W.Opcode).str());
        auto *MI = MF.CreateMachineInstr(ST->getInstrInfo()->get(W.Opcode),
                                         DebugLoc());
        MCInst MC;
        MC.setOpcode(W.Opcode);
        const auto *Desc = Schedule.resolveSchedClass(MI);
        ASSERT_TRUE(Desc->isValid());
        ASSERT_FALSE(Desc->isVariant());
        const unsigned Expected = Protected ? W.Protected : W.Real;
        EXPECT_DOUBLE_EQ(Schedule.computeReciprocalThroughput(MI), Expected);
        EXPECT_DOUBLE_EQ(Schedule.computeReciprocalThroughput(MC), Expected);
        EXPECT_EQ(Schedule.computeInstrLatency(MI),
                  Desc->NumWriteLatencyEntries ? Expected : 0u);
        EXPECT_EQ(Schedule.computeInstrLatency(MC),
                  Desc->NumWriteLatencyEntries ? Expected : 0u);
      }
      for (unsigned Opcode :
           {X86::ADD32rr, X86::ENTER, X86::PUSHA16, X86::LAR16rr, X86::LGDT16m})
        EXPECT_FALSE(Model
                         .getSchedClassDesc(
                             ST->getInstrInfo()->get(Opcode).getSchedClass())
                         ->isValid());
    }
  }
  using T = TargetTransformInfo;
  for (StringRef Tune : {"i8086", "i8088", "i80186", "i80188", "i80286"}) {
    for (bool Protected : {false, true}) {
      auto &Near = function("i80286", Tune,
                            Protected ? "+protected-mode" : "-protected-mode");
      auto &Far =
          *Function::Create(Near.getFunctionType(),
                            GlobalValue::ExternalLinkage, 5, "farret", &M);
      Far.copyAttributesFrom(&Near);
      auto &Interrupt = function(
          "i80286", Tune, Protected ? "+protected-mode" : "-protected-mode");
      Interrupt.addFnAttr("ia16-interrupt");
      for (auto Kind : {T::TCK_CodeSize, T::TCK_Latency, T::TCK_RecipThroughput,
                        T::TCK_SizeAndLatency}) {
        const bool Size = Kind == T::TCK_CodeSize;
        const unsigned P = !Size && (Tune == "i8088" || Tune == "i80188");
        EXPECT_EQ(TM->getTargetTransformInfo(Near).getCFInstrCost(
                      Instruction::Ret, Kind),
                  Size ? 1 : 2 + P);
        EXPECT_EQ(TM->getTargetTransformInfo(Far).getCFInstrCost(
                      Instruction::Ret, Kind),
                  Size ? 1 : 4 + 2 * P + 4 * Protected);
        EXPECT_EQ(TM->getTargetTransformInfo(Interrupt).getCFInstrCost(
                      Instruction::Ret, Kind),
                  Size ? 1 : 12 + 3 * P + 4 * Protected);
      }
    }
  }
  // A tiny direct far call is PUSH CS plus a near call, without a CS reload.
  std::string Error;
  Triple TT = TM->getTargetTriple();
  const Target *Target = TargetRegistry::lookupTarget("", TT, Error);
  ASSERT_NE(Target, nullptr) << Error;
  TM.reset(static_cast<IA16TargetMachine *>(Target->createTargetMachine(
      Triple("ia16-unknown-none-elf"), "i80286", "+protected-mode",
      TargetOptions(), std::nullopt, CodeModel::Tiny,
      CodeGenOptLevel::Default)));
  auto &Tiny = function("i80286", "i80286", "+protected-mode");
  auto *Callee =
      Function::Create(Tiny.getFunctionType(), GlobalValue::ExternalLinkage, 5,
                       "tinycallee", &M);
  auto TTI = TM->getTargetTransformInfo(Tiny);
  EXPECT_EQ(TTI.getCallInstrCost(Callee, Type::getVoidTy(Context), {},
                                 T::TCK_CodeSize),
            2);
  EXPECT_EQ(TTI.getCallInstrCost(Callee, Type::getVoidTy(Context), {},
                                 T::TCK_Latency),
            9);
}
