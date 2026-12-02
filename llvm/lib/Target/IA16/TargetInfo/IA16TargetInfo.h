// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef LLVM_LIB_TARGET_IA16_TARGETINFO_IA16TARGETINFO_H
#define LLVM_LIB_TARGET_IA16_TARGETINFO_IA16TARGETINFO_H
#include "llvm/Support/Compiler.h"

namespace llvm {
class Target;
LLVM_ABI Target &getTheIA16Target();
} // namespace llvm
#endif
