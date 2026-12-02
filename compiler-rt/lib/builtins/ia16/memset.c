//===-- memset.c - IA-16 byte fill ---------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "int_lib.h"

COMPILER_RT_ABI void *memset(void *destination, int value, __SIZE_TYPE__ size) {
  unsigned char *destination_bytes = (unsigned char *)destination;
  unsigned char byte = (unsigned char)value;

  for (__SIZE_TYPE__ index = 0; index != size; ++index)
    destination_bytes[index] = byte;
  return destination;
}
