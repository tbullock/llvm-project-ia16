include_directories(${LLVM_MAIN_SRC_DIR}/lib/Target/X86
                    ${CMAKE_CURRENT_BINARY_DIR}
                    ${CMAKE_CURRENT_SOURCE_DIR}/../MCTargetDesc)

set(LLVM_TARGET_DEFINITIONS ${CMAKE_CURRENT_SOURCE_DIR}/../X86.td)

tablegen(LLVM X86GenAsmMatcher.inc -gen-asm-matcher)
tablegen(LLVM X86GenAsmWriter.inc -gen-asm-writer)
tablegen(LLVM X86GenAsmWriter1.inc -gen-asm-writer -asmwriternum=1)
tablegen(LLVM X86GenCallingConv.inc -gen-callingconv)
tablegen(LLVM X86GenDAGISel.inc -gen-dag-isel)
tablegen(LLVM X86GenDisassemblerTables.inc -gen-disassembler)
tablegen(LLVM X86GenInstrMapping.inc -gen-x86-instr-mapping)
tablegen(LLVM X86GenExegesis.inc -gen-exegesis)
tablegen(LLVM X86GenFastISel.inc -gen-fast-isel)
tablegen(LLVM X86GenGlobalISel.inc -gen-global-isel)
tablegen(LLVM X86GenInstrInfo.inc -gen-instr-info
                                  -instr-info-expand-mi-operand-info=0)
tablegen(LLVM X86GenMnemonicTables.inc -gen-x86-mnemonic-tables -asmwriternum=1)
tablegen(LLVM X86GenRegisterBank.inc -gen-register-bank)
tablegen(LLVM X86GenRegisterInfo.inc -gen-register-info)
tablegen(LLVM X86GenSDNodeInfo.inc -gen-sd-node-info)
tablegen(LLVM X86GenSubtargetInfo.inc -gen-subtarget)
tablegen(LLVM X86GenFoldTables.inc -gen-x86-fold-tables -asmwriternum=1)
tablegen(LLVM X86GenPreLegalizeGICombiner.inc -gen-global-isel-combiner
              -combiners="X86PreLegalizerCombiner")
tablegen(LLVM X86GenPostLegalizeGICombiner.inc -gen-global-isel-combiner
              -combiners="X86PostLegalizerCombiner")
set(LLVM_TARGET_DEFINITIONS ${CMAKE_CURRENT_SOURCE_DIR}/../X86Options.td)
tablegen(LLVM X86Options.inc -gen-opt-parser-defs)

set(LLVM_TARGET_DEFINITIONS
    ${CMAKE_CURRENT_SOURCE_DIR}/../MCTargetDesc/X86MCOptions.td)
tablegen(LLVM X86MCOptions.inc -gen-opt-parser-defs)

add_public_tablegen_target(X86CommonTableGen)

add_llvm_component_library(LLVMX86MCCommon
  PARTIAL_SOURCES_INTENDED
  ../MCTargetDesc/X86ATTInstPrinter.cpp
  ../MCTargetDesc/X86IntelInstPrinter.cpp
  ../MCTargetDesc/X86InstComments.cpp
  ../MCTargetDesc/X86InstPrinterCommon.cpp
  ../MCTargetDesc/X86EncodingOptimization.cpp
  ../MCTargetDesc/X86ShuffleDecode.cpp
  ../MCTargetDesc/X86AsmBackend.cpp
  ../MCTargetDesc/X86MCTargetDesc.cpp
  ../MCTargetDesc/X86MCAsmInfo.cpp
  ../MCTargetDesc/X86MCCodeEmitter.cpp
  ../MCTargetDesc/X86MCLFIRewriter.cpp
  ../MCTargetDesc/X86MachObjectWriter.cpp
  ../MCTargetDesc/X86MnemonicTables.cpp
  ../MCTargetDesc/X86ELFObjectWriter.cpp
  ../MCTargetDesc/X86WinCOFFObjectWriter.cpp
  ../MCTargetDesc/X86WinCOFFStreamer.cpp
  ../MCTargetDesc/X86WinCOFFTargetStreamer.cpp

  LINK_COMPONENTS
  BinaryFormat
  CodeGenTypes
  MC
  MCDisassembler
  Option
  Support
  TargetParser

  DEPENDS
  X86CommonTableGen
  )

add_llvm_component_library(LLVMX86AsmParserCommon
  PARTIAL_SOURCES_INTENDED
  ../AsmParser/X86AsmParser.cpp

  LINK_COMPONENTS
  MC
  MCParser
  Support
  X86MCCommon

  DEPENDS
  X86CommonTableGen
  )

add_llvm_component_library(LLVMX86DisassemblerCommon
  PARTIAL_SOURCES_INTENDED
  ../Disassembler/X86Disassembler.cpp

  LINK_COMPONENTS
  MC
  MCDisassembler
  X86MCCommon
  Support

  DEPENDS
  X86CommonTableGen
  )

add_llvm_component_library(LLVMX86CodeGenCommon
  PARTIAL_SOURCES_INTENDED
  X86GenCodeGen.cpp
  DEPENDS X86CommonTableGen
  LINK_COMPONENTS CodeGen CodeGenTypes Core MC Support TargetParser X86MCCommon
  )
