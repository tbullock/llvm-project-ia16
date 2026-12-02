include_directories(${PROJECT_SOURCE_DIR}/lib/Target/IA16
  ${PROJECT_SOURCE_DIR}/lib/Target/X86
  ${PROJECT_BINARY_DIR}/lib/Target/X86/Shared)
set(LLVM_LINK_COMPONENTS Analysis AsmParser CodeGen Core MC SelectionDAG Support
  Target TargetParser IA16CodeGen IA16Desc IA16Info IA16Disassembler)
add_llvm_target_unittest(IA16Tests IA16SubtargetTest.cpp IA16MCAnalysisTest.cpp)
