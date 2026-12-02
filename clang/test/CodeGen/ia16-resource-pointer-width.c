// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Resource-header typedefs retain the default pointer representation.
// RUN: %clang -target ia16-unknown-none-elf -march=i8086 -mcmodel=tiny -std=c17 -ffreestanding -fsyntax-only %s
// RUN: %clang -target ia16-unknown-none-elf -march=i8086 -mcmodel=small -std=c17 -ffreestanding -fsyntax-only %s
// RUN: %clang -target ia16-unknown-none-elf -march=i8086 -mcmodel=medium -std=c17 -ffreestanding -fsyntax-only %s
// RUN: %clang -target ia16-unknown-none-elf -march=i8086 -mcmodel=compact -std=c17 -ffreestanding -fsyntax-only %s
// RUN: %clang -target ia16-unknown-none-elf -march=i8086 -mcmodel=large -std=c17 -ffreestanding -fsyntax-only %s
// RUN: %clang -target ia16-unknown-none-elf -march=i8086 -mcmodel=huge -std=c17 -ffreestanding -fsyntax-only %s

// Consume Clang's real resource header, with no hosted-runtime include path.
// If an optional integer-pointer typedef is published, it must have enough
// representation bits for the selected ordinary void pointer. This checks a
// necessary width condition only; separate booted probes check round trips.
#include <stdint.h>
#ifdef UINTPTR_MAX
_Static_assert(sizeof(uintptr_t) >= sizeof(void *),
               "published uintptr_t must retain the ordinary pointer encoding");
uintptr_t resource_encode_unsigned(void *value) { return (uintptr_t)value; }
void *resource_decode_unsigned(uintptr_t value) { return (void *)value; }
#endif
#ifdef INTPTR_MAX
_Static_assert(sizeof(intptr_t) >= sizeof(void *),
               "published intptr_t must retain the ordinary pointer encoding");
intptr_t resource_encode_signed(void *value) { return (intptr_t)value; }
void *resource_decode_signed(intptr_t value) { return (void *)value; }
#endif
