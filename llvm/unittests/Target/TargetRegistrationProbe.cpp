// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/MC/MCAsmBackend.h"
#include "llvm/MC/MCCodeEmitter.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCDisassembler/MCDisassembler.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCParser/MCAsmParser.h"
#include "llvm/MC/MCParser/MCTargetAsmParser.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Target/TargetMachine.h"
#include <memory>
using namespace llvm;

#define INITIALIZE(Arch)                                                       \
  LLVMInitialize##Arch##TargetInfo();                                          \
  LLVMInitialize##Arch##Target();                                              \
  LLVMInitialize##Arch##TargetMC();                                            \
  LLVMInitialize##Arch##AsmPrinter();                                          \
  LLVMInitialize##Arch##AsmParser();                                           \
  LLVMInitialize##Arch##Disassembler();

int main() {
#ifdef PROBE_TARGET
#define APPLY(Target) INITIALIZE(Target)
  APPLY(PROBE_TARGET)
#else
  InitializeAllTargetInfos();
  InitializeAllTargets();
  InitializeAllTargetMCs();
  InitializeAllAsmPrinters();
  InitializeAllAsmParsers();
  InitializeAllDisassemblers();
#endif
  unsigned Count = 0;
  for (const Target &T : TargetRegistry::targets()) {
#ifdef PROBE_BACKEND
    if (StringRef(T.getBackendName()) != PROBE_BACKEND) {
      errs() << "unexpected target: " << T.getName() << '\n';
      return 1;
    }
#endif
    // Some unrelated LLVM targets do not implement all six MC/CodeGen families.
    // This consumer checks the three backends used by target-isolation
    // controls.
    StringRef BackendName = T.getBackendName();
    if (BackendName != "IA16" && BackendName != "X86" &&
        BackendName != "AArch64") {
      outs() << T.getName() << ": configured target available\n";
      ++Count;
      continue;
    }
    Triple TT(StringRef(T.getName()) == "ia16"  ? "ia16-pc-dos-elf"
              : StringRef(T.getName()) == "x86" ? "i386-unknown-linux-gnu"
              : StringRef(T.getName()) == "x86-64"
                  ? "x86_64-unknown-linux-gnu"
                  : "aarch64-unknown-linux-gnu");
    std::string Error;
    if (TargetRegistry::lookupTarget(T.getName(), TT, Error) != &T)
      return 2;
    auto MRI = std::unique_ptr<MCRegisterInfo>(T.createMCRegInfo(TT));
    auto MII = std::unique_ptr<MCInstrInfo>(T.createMCInstrInfo());
    auto STI =
        std::unique_ptr<MCSubtargetInfo>(T.createMCSubtargetInfo(TT, "", ""));
    MCTargetOptions Options;
    if (!MRI || !MII || !STI)
      return 3;
    auto MAI = std::unique_ptr<MCAsmInfo>(T.createMCAsmInfo(*MRI, TT, Options));
    if (!MAI)
      return 4;
    SourceMgr SM;
    SM.AddNewSourceBuffer(MemoryBuffer::getMemBuffer(""), SMLoc());
    MCContext Ctx(TT, *MAI, *MRI, *STI, &SM);
    auto Backend = std::unique_ptr<MCAsmBackend>(
        T.createMCAsmBackend(*STI, *MRI, Options));
    auto Emitter =
        std::unique_ptr<MCCodeEmitter>(T.createMCCodeEmitter(*MII, Ctx));
    auto Decoder =
        std::unique_ptr<MCDisassembler>(T.createMCDisassembler(*STI, Ctx));
    auto Streamer = std::unique_ptr<MCStreamer>(createNullStreamer(Ctx));
    auto Parser = std::unique_ptr<MCAsmParser>(
        createMCAsmParser(SM, Ctx, *Streamer, *MAI));
    auto TargetParser = std::unique_ptr<MCTargetAsmParser>(
        T.createMCAsmParser(*STI, *Parser, *MII));
    auto TM = std::unique_ptr<TargetMachine>(
        T.createTargetMachine(TT, "", "", TargetOptions(), std::nullopt));
    if (!Backend || !Emitter || !Decoder || !TargetParser || !TM)
      return 5;
    auto Printer = std::unique_ptr<AsmPrinter>(T.createAsmPrinter(
        *TM, std::unique_ptr<MCStreamer>(createNullStreamer(Ctx))));
    if (!Printer)
      return 6;
    outs() << T.getName()
           << ": six initializer families and factories available\n";
    ++Count;
  }
  return Count ? 0 : 7;
}
