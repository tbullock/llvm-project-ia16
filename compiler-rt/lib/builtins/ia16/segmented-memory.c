// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Two pointer representations, one maintained byte-copy implementation.
// Compile with IA16_MEMORY_AS=2 for normalized real-mode pointers, or 1 for
// descriptor-relative protected-mode pointers. Counts follow size_t32.
#ifndef IA16_MEMORY_AS
#error IA16_MEMORY_AS is required
#endif
#define ADDRESS __attribute__((address_space(IA16_MEMORY_AS)))
#if IA16_MEMORY_AS == 2
#define COPY __ia16_memcpy_huge
#define MOVE __ia16_memmove_huge
#define FILL __ia16_memset_huge
#elif IA16_MEMORY_AS == 1
#define COPY __ia16_memcpy_far
#define MOVE __ia16_memmove_far
#define FILL __ia16_memset_far
#else
#error unsupported memory helper address space
#endif

typedef __UINT32_TYPE__ u32;
typedef __SIZE_TYPE__ count;
typedef volatile unsigned char ADDRESS *destination;
typedef const volatile unsigned char ADDRESS *source;

static u32 address(source p) {
  u32 bits = (u32)p;
#if defined(__IA16_PROTECTED_MODE__)
  // ABI0.6 AS2 is already a logical byte address, including overlap distances.
  return bits;
#else
  return (bits >> 16) * 16 + (bits & 65535UL);
#endif
}

void COPY(void ADDRESS *dst, const void ADDRESS *src, count n) {
  destination d = (destination)dst;
  source s = (source)src;
  // Volatile bytes preserve the intrinsic's observable accesses and prevent
  // loop-to-libcall optimization from introducing helper recursion.
  for (count i = 0; i != n; ++i)
    d[i] = s[i];
}

void MOVE(void ADDRESS *dst, const void ADDRESS *src, count n) {
  destination d = (destination)dst;
  source s = (source)src;
  u32 da = address(d), sa = address(s);
  if (da > sa && da - sa < n) {
    while (n) {
      --n;
      d[n] = s[n];
    }
  } else {
    for (count i = 0; i != n; ++i)
      d[i] = s[i];
  }
}

void FILL(void ADDRESS *dst, int value, count n) {
  destination d = (destination)dst;
  for (count i = 0; i != n; ++i)
    d[i] = (unsigned char)value;
}
