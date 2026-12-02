// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "MCTargetDesc/X86MCTargetDesc.h"
#include "llvm/ADT/StringExtras.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCDisassembler/MCDisassembler.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInstPrinter.h"
#include "llvm/MC/MCInstrAnalysis.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/MCTargetOptions.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/raw_ostream.h"
#include "gtest/gtest.h"

using namespace llvm;

extern "C" void LLVMInitializeIA16TargetInfo();
extern "C" void LLVMInitializeIA16TargetMC();
extern "C" void LLVMInitializeIA16Disassembler();

TEST(IA16MCAnalysis, ExplicitSegmentContextAndPrinterAgreement) {
  LLVMInitializeIA16TargetInfo();
  LLVMInitializeIA16TargetMC();
  LLVMInitializeIA16Disassembler();
  Triple TT("ia16-unknown-none-elf");
  EXPECT_FALSE(TT.isX86());
  std::string Error;
  const Target *T = TargetRegistry::lookupTarget("", TT, Error);
  ASSERT_NE(T, nullptr) << Error;
  std::unique_ptr<MCRegisterInfo> MRI(T->createMCRegInfo(TT));
  std::unique_ptr<MCInstrInfo> MII(T->createMCInstrInfo());
  std::unique_ptr<MCAsmInfo> MAI(
      T->createMCAsmInfo(*MRI, TT, MCTargetOptions()));
  std::unique_ptr<MCSubtargetInfo> STI(
      T->createMCSubtargetInfo(TT, "i80286", ""));
  MCContext Ctx(TT, *MAI, *MRI, *STI);
  std::unique_ptr<MCDisassembler> Dis(T->createMCDisassembler(*STI, Ctx));
  std::unique_ptr<MCInstrAnalysis> MIA(T->createMCInstrAnalysis(MII.get()));
  ASSERT_NE(MIA, nullptr);
  EXPECT_EQ(MAI->getCodePointerSize(), 4u);

  struct Case {
    SmallVector<uint8_t, 4> Bytes;
    uint64_t Base, Offset, Expected;
  };
  // Explicit targets, independent of the implementation's modulo expression.
  const Case Cases[] = {
      {{0xeb, 0x7f}, 0, 0, 129},
      {{0x75, 0x80}, 0, 0, 65410},
      {{0xe9, 0x40, 0x9c}, 0, 0, 40003},
      {{0xe8, 0xba, 0x63}, 0, 40003, 0},
      {{0x2e, 0xe8, 0, 0}, 0x380000, 9, 0x38000d},
      {{0xe9, 0, 0}, 0x380000, 65533, 0x380000},
      {{0x75, 0}, 0x480000, 65534, 0x480000},
      {{0xeb, 0x80}, 0x480000, 0, 0x48ff82},
      {{0xe8, 0x7f, 0}, 0x1230, 0xedc0, 0x10072},
      {{0xe9, 0xfc, 0xff}, 0x1230, 0, 0x1122f},
      // Decodable 386 overrides retain linear display, not 16-bit wrapping.
      {{0x66, 0xe8, 0, 0, 1, 0}, 0x380000, 0, 0x390006},
      {{0x66, 0xe9, 0, 0, 1, 0}, 0x480000, 0, 0x490006},
  };
  for (const Case &C : Cases) {
    SCOPED_TRACE(C.Base + C.Offset);
    MCInst Inst;
    uint64_t Size = 0, Target = 0;
    ASSERT_EQ(
        Dis->getInstruction(Inst, Size, C.Bytes, C.Base + C.Offset, nulls()),
        MCDisassembler::Success);
    ASSERT_EQ(Size, C.Bytes.size());
    MIA->setCodeSegmentBase(C.Base);
    MIA->resetState(); // Must not discard object configuration.
    ASSERT_TRUE(MIA->evaluateBranch(Inst, C.Base + C.Offset, Size, Target));
    EXPECT_EQ(Target, C.Expected);
    for (unsigned Syntax : {0u, 1u}) {
      std::unique_ptr<MCInstPrinter> IP(
          T->createMCInstPrinter(TT, Syntax, *MAI, *MII, *MRI));
      IP->setMCInstrAnalysis(MIA.get());
      IP->setPrintBranchImmAsAddress(true);
      IP->setPrintImmHex(true);
      std::string Output;
      raw_string_ostream OS(Output);
      IP->printInst(&Inst, C.Base + C.Offset + Size, "", *STI, OS);
      std::string Expected = "0x" + utohexstr(C.Expected, true);
      size_t At = Output.find(Expected);
      ASSERT_NE(At, std::string::npos) << Output;
      EXPECT_TRUE(At + Expected.size() == Output.size() ||
                  !isHexDigit(Output[At + Expected.size()]))
          << Output;
    }
  }

  MCInst Inst;
  Inst.setOpcode(X86::JMP_2);
  Inst.addOperand(MCOperand::createImm(-4));
  uint64_t Target;
  MIA->setCodeSegmentBase(std::nullopt);
  ASSERT_TRUE(MIA->evaluateBranch(Inst, 0x1230, 3, Target));
  EXPECT_EQ(Target, 0x122fu); // Unknown CS retains linear object arithmetic.
  MIA->setCodeSegmentBase(0x480000);
  ASSERT_TRUE(MIA->evaluateBranch(Inst, 0x480000, 3, Target));
  EXPECT_EQ(Target, 0x48ffffu);
  Inst.getOperand(0) = MCOperand::createExpr(
      MCSymbolRefExpr::create(Ctx.getOrCreateSymbol("external"), Ctx));
  EXPECT_FALSE(MIA->evaluateBranch(Inst, 0x480000, 3, Target));
}
