add_llvm_component_library(LLVMIA16AsmParser
  IA16AsmParserInit.cpp
  LINK_COMPONENTS X86AsmParserCommon IA16Info
  ADD_TO_COMPONENT IA16
  )
