add_llvm_component_group(IA16)
include_directories(${LLVM_MAIN_SRC_DIR}/lib/Target/X86
                    ${LLVM_BINARY_DIR}/lib/Target/X86/Shared)
list(APPEND LLVM_COMMON_DEPENDS X86CommonTableGen)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
add_llvm_target(IA16CodeGen
  IA16AsmPrinter.cpp
  IA16FrameLowering.cpp
  IA16ISelDAGToDAG.cpp
  IA16ISelLowering.cpp
  IA16InstrInfo.cpp
  IA16RegisterInfo.cpp
  IA16Subtarget.cpp
  IA16TargetMachine.cpp
  IA16TargetTransformInfo.cpp
  LINK_COMPONENTS
  Analysis AsmPrinter CodeGen CodeGenTypes Core MC SelectionDAG Support Target
  TargetParser TransformUtils IA16Desc IA16Info X86CodeGenCommon
  ADD_TO_COMPONENT IA16
  )
add_subdirectory(TargetInfo)
add_subdirectory(MCTargetDesc)
add_subdirectory(AsmParser)
add_subdirectory(Disassembler)
