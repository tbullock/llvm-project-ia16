add_llvm_component_library(LLVMIA16Disassembler
  IA16DisassemblerInit.cpp
  LINK_COMPONENTS X86DisassemblerCommon IA16Info
  ADD_TO_COMPONENT IA16
  )
