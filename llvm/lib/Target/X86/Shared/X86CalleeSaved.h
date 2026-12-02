// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef LLVM_LIB_TARGET_X86_SHARED_X86CALLEESAVED_H
#define LLVM_LIB_TARGET_X86_SHARED_X86CALLEESAVED_H
#include "llvm/MC/MCRegister.h"
#include "llvm/Support/Compiler.h"
#include <cstdint>
namespace llvm {
enum class X86CalleeSavedSet : unsigned {
#define X86_CSR(Name) Name,
#include "X86CalleeSaved.def"
#undef X86_CSR
  Count
};
LLVM_ABI const MCPhysReg *getX86CalleeSavedList(X86CalleeSavedSet Set);
LLVM_ABI const uint32_t *getX86CalleeSavedMask(X86CalleeSavedSet Set);
} // namespace llvm
#endif
