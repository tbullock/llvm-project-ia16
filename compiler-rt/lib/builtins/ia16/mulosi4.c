// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Isolated IA16 private libcall proposal, not a public ordinary-C ABI.
#include <limits.h>
#include <stdint.h>
#ifndef __IA16__
#error "IA16 status-pointer adapter must only be compiled for IA16"
#endif
_Static_assert(sizeof(int) == 2 && sizeof(int32_t) == 4 && sizeof(int64_t) == 8,
               "IA16 checked32 private ABI widths");
_Static_assert(sizeof(int __seg_ss *) == 2,
               "private status pointer is an SS offset");
/* LLVM's private lowering passes two signed32 values and a native-int16
 * caller-stack overflow cell as a two-byte SS offset. Signed32 products fit
 * signed64 exactly (largest magnitude2^62), so the multiplication is defined.
 * __muldi3 supplies the existing plain wide-product closure. */
int32_t __mulosi4(int32_t a, int32_t b, int __seg_ss *overflow) {
  int64_t wide = (int64_t)a * (int64_t)b;
  *overflow = (wide < INT32_MIN || wide > INT32_MAX);
  /* Target two's-complement signed conversion follows compiler-rt's integer
   * representation contract; unsigned narrowing specifies the low32 bits. */
  return (int32_t)(uint32_t)wide;
}
