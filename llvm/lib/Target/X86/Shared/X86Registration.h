// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef LLVM_LIB_TARGET_X86_SHARED_X86REGISTRATION_H
#define LLVM_LIB_TARGET_X86_SHARED_X86REGISTRATION_H
#include "llvm/Support/Compiler.h"
namespace llvm {
class Target;
LLVM_ABI void registerX86TargetMC(Target &T, bool Is64Bit, bool IsIA16 = false);
LLVM_ABI void registerX86AsmParser(Target &T);
LLVM_ABI void registerX86Disassembler(Target &T);
} // namespace llvm
#endif
