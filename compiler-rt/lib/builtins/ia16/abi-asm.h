// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef IA16_BUILTINS_ABI_ASM_H
#define IA16_BUILTINS_ABI_ASM_H
#if defined(__IA16_CMODEL_MEDIUM__) || defined(__IA16_CMODEL_LARGE__) ||       \
    defined(__IA16_CMODEL_HUGE__)
#define IA16_ARG0 6
#define IA16_RETURN lretw
#else
#define IA16_ARG0 4
#define IA16_RETURN retw
#endif
#endif
