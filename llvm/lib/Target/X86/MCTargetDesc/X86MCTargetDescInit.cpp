// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "Shared/X86Registration.h"
#include "TargetInfo/X86TargetInfo.h"
#include "llvm-c/Visibility.h"
using namespace llvm;
extern "C" LLVM_C_ABI void LLVMInitializeX86TargetMC() {
  registerX86TargetMC(getTheX86_32Target(), false);
  registerX86TargetMC(getTheX86_64Target(), true);
}
