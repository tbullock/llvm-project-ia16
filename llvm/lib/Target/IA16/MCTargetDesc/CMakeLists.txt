add_llvm_component_library(LLVMIA16Desc
  IA16MCTargetDescInit.cpp
  LINK_COMPONENTS X86MCCommon IA16Info
  ADD_TO_COMPONENT IA16
  )
