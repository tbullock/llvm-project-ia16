//===-- memmove.c - IA-16 overlap-safe byte copy --------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "int_lib.h"

COMPILER_RT_ABI void *memmove(void *destination, const void *source,
                              __SIZE_TYPE__ size) {
  unsigned char *destination_bytes = (unsigned char *)destination;
  const unsigned char *source_bytes = (const unsigned char *)source;
  // Comparing pointer encodings can reverse the order of physical aliases.
  // Converting near pointers to far retains DS; huge/far already carry it.
  __UINT32_TYPE__ destination_address =
      (__UINT32_TYPE__)(void __far *)destination;
  __UINT32_TYPE__ source_address = (__UINT32_TYPE__)(const void __far *)source;
#ifndef __IA16_PROTECTED_MODE__
  destination_address =
      (destination_address >> 16) * 16 + (destination_address & 65535UL);
  source_address = (source_address >> 16) * 16 + (source_address & 65535UL);
#endif

  if (destination_address > source_address &&
      destination_address - source_address < size) {
    while (size != 0) {
      --size;
      destination_bytes[size] = source_bytes[size];
    }
  } else {
    for (__SIZE_TYPE__ index = 0; index != size; ++index)
      destination_bytes[index] = source_bytes[index];
  }
  return destination;
}
