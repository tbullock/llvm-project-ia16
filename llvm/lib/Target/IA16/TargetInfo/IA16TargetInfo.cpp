// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "IA16TargetInfo.h"
#include "llvm-c/Visibility.h"
#include "llvm/MC/TargetRegistry.h"
using namespace llvm;
Target &llvm::getTheIA16Target() {
  static Target T;
  return T;
}
extern "C" LLVM_C_ABI void LLVMInitializeIA16TargetInfo() {
  RegisterTarget<Triple::ia16, false> X(
      getTheIA16Target(), "ia16", "16-bit Intel 8086 through 80286", "IA16");
}
