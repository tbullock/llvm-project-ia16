foreach(t ${LLVM_TARGETS_TO_BUILD})
  if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${t})
    add_subdirectory(${t})
  endif()
endforeach()

set(LLVM_LINK_COMPONENTS Core Target AllTargetsCodeGens AllTargetsDescs AllTargetsInfos)

add_llvm_unittest(TargetMachineCTests
  TargetMachineOptionsTest.cpp
  PARTIAL_SOURCES_INTENDED
)

# Each executable starts with an empty registry. Per-target links also exercise
# the public component dependency closure without another backend's components.
if(NOT LLVM_BUILD_TESTS)
  set(EXCLUDE_FROM_ALL ON)
endif()
set(LLVM_LINK_COMPONENTS AllTargetsCodeGens AllTargetsDescs AllTargetsInfos
  AllTargetsAsmParsers AllTargetsDisassemblers AsmPrinter MCParser)
add_llvm_executable(TargetRegistrationProbe TargetRegistrationProbe.cpp
  DISABLE_LLVM_LINK_LLVM_DYLIB PARTIAL_SOURCES_INTENDED)
foreach(t X86 IA16 AArch64)
  if(t IN_LIST LLVM_TARGETS_TO_BUILD)
    set(LLVM_LINK_COMPONENTS ${t}CodeGen ${t}Desc ${t}Info ${t}AsmParser
      ${t}Disassembler AsmPrinter MCParser)
    add_llvm_executable(${t}RegistrationProbe TargetRegistrationProbe.cpp
      DISABLE_LLVM_LINK_LLVM_DYLIB PARTIAL_SOURCES_INTENDED)
    target_compile_definitions(${t}RegistrationProbe PRIVATE
      PROBE_TARGET=${t} PROBE_BACKEND="${t}")
  endif()
endforeach()
