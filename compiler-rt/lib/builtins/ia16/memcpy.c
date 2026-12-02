//===-- memcpy.c - IA-16 byte copy ----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "int_lib.h"

COMPILER_RT_ABI void *memcpy(void *destination, const void *source,
                             __SIZE_TYPE__ size) {
  unsigned char *destination_bytes = (unsigned char *)destination;
  const unsigned char *source_bytes = (const unsigned char *)source;

  for (__SIZE_TYPE__ index = 0; index != size; ++index)
    destination_bytes[index] = source_bytes[index];
  return destination;
}
