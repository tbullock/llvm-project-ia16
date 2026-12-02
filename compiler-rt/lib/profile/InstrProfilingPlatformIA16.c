/*===- InstrProfilingPlatformIA16.c - IA-16 manual profile collection
-------===*\
|* Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
|* See https://llvm.org/LICENSE.txt for license information.
|* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
\*===----------------------------------------------------------------------===*/

#include "InstrProfiling.h"

/* ELF section discovery needs no constructors. This is the manual-runtime
 * idiom used by baremetal clients: there is no automatic file registration. */
int INSTR_PROF_PROFILE_RUNTIME_VAR = 0;

/* Native memory ABI, not a serialized raw profile. Input sections and their
 * final end are aligned to eight bytes by the IA-16 linker scripts. */
_Static_assert(sizeof(uint64_t) == 8, "profile counters require i64");
_Static_assert(sizeof(void *) == 2, "profile data requires near pointers");
_Static_assert(sizeof(__llvm_profile_data) == 48, "profile data stride");
_Static_assert(_Alignof(__llvm_profile_data) == 8, "profile data alignment");
_Static_assert(offsetof(__llvm_profile_data, CounterPtr) == 16,
               "counter offset");
_Static_assert(offsetof(__llvm_profile_data, NumCounters) == 26,
               "counter count");
_Static_assert(offsetof(__llvm_profile_data, NumBitmapBytes) == 38,
               "bitmap size");
