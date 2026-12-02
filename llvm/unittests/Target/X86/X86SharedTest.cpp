// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "Shared/X86CalleeSaved.h"
#include "X86InstrInfo.h"
#include "X86Subtarget.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Target/TargetMachine.h"
#include "gtest/gtest.h"
using namespace llvm;

TEST(X86SharedTest, CalleeSavedTableIdentity) {
  LLVMInitializeX86TargetInfo();
  LLVMInitializeX86Target();
  LLVMInitializeX86TargetMC();
  Triple TT("x86_64-unknown-linux-gnu");
  std::string Error;
  const Target *T = TargetRegistry::lookupTarget(TT, Error);
  ASSERT_NE(T, nullptr) << Error;
  auto TM = std::unique_ptr<TargetMachine>(
      T->createTargetMachine(TT, "", "", TargetOptions(), std::nullopt));
  LLVMContext Context;
  Module M("shared-tables", Context);
  Function *F =
      Function::Create(FunctionType::get(Type::getVoidTy(Context), false),
                       GlobalValue::ExternalLinkage, "f", M);
  const auto *RI = TM->getSubtargetImpl(*F)->getRegisterInfo();
  auto Names = RI->getRegMaskNames();
  auto Masks = RI->getRegMasks();
#define X86_CSR(Name)                                                          \
  {                                                                            \
    auto It = llvm::find_if(                                                   \
        Names, [](const char *N) { return StringRef(N) == #Name; });           \
    ASSERT_NE(It, Names.end()) << #Name;                                       \
    EXPECT_EQ(Masks[It - Names.begin()],                                       \
              getX86CalleeSavedMask(X86CalleeSavedSet::Name));                 \
    const MCPhysReg *Saved = getX86CalleeSavedList(X86CalleeSavedSet::Name);   \
    unsigned Count = 0;                                                        \
    while (*Saved && Count < RI->getNumRegs()) {                               \
      EXPECT_LT(*Saved, RI->getNumRegs());                                     \
      ++Saved;                                                                 \
      ++Count;                                                                 \
    }                                                                          \
    EXPECT_EQ(*Saved, 0u);                                                     \
  }
#include "Shared/X86CalleeSaved.def"
#undef X86_CSR
}

TEST(X86SharedTest, InverseBranchCondition) {
  for (unsigned CC = 0; CC <= X86::LAST_VALID_COND; ++CC) {
    auto Condition = static_cast<X86::CondCode>(CC);
    EXPECT_EQ(X86::GetOppositeBranchCondition(
                  X86::GetOppositeBranchCondition(Condition)),
              Condition);
  }
}

TEST(X86SharedTest, MCInstructionLatency) {
  LLVMInitializeX86TargetInfo();
  LLVMInitializeX86Target();
  LLVMInitializeX86TargetMC();
  Triple TT("x86_64-unknown-linux-gnu");
  std::string Error;
  const Target *T = TargetRegistry::lookupTarget(TT, Error);
  ASSERT_NE(T, nullptr) << Error;
  std::unique_ptr<MCSubtargetInfo> STI(
      T->createMCSubtargetInfo(TT, "btver2", ""));
  std::unique_ptr<MCInstrInfo> II(T->createMCInstrInfo());
  const auto &Model = STI->getSchedModel();
  MCInst Add;
  Add.setOpcode(X86::ADD32rr);
  Add.addOperand(MCOperand::createReg(X86::EAX));
  Add.addOperand(MCOperand::createReg(X86::EAX));
  Add.addOperand(MCOperand::createReg(X86::EBX));
  EXPECT_FALSE(
      Model.getSchedClassDesc(II->get(Add.getOpcode()).getSchedClass())
          ->isVariant());
  EXPECT_EQ(Model.computeInstrLatency(*STI, *II, Add), 1);
  MCInst Xor = Add;
  Xor.setOpcode(X86::XOR32rr);
  EXPECT_TRUE(Model.getSchedClassDesc(II->get(Xor.getOpcode()).getSchedClass())
                  ->isVariant());
  EXPECT_EQ(Model.computeInstrLatency(*STI, *II, Xor), 1);
  Xor.getOperand(2).setReg(X86::EAX);
  EXPECT_EQ(Model.computeInstrLatency(*STI, *II, Xor), 0);
}
