//===- IA16CodeBanks.h ------------------------------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLD_ELF_IA16_CODE_BANKS_H
#define LLD_ELF_IA16_CODE_BANKS_H

#include <cstdint>

namespace lld::elf {
struct Ctx;
class Symbol;
// Test the defining input's rights and effective extent before output merging.
bool isIA16NearCodeTarget(const Symbol &symbol, int64_t addend);
void createIA16CodeBanks(Ctx &ctx);
void checkIA16CodeBanks(Ctx &ctx);
} // namespace lld::elf

#endif
