//===-- lshrsi3.S - 32-bit logical right shift for IA-16 -----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "../assembly.h"
#include "abi-asm.h"

// su_int __lshrsi3(su_int value, int count);
// See ashlsi3.S for the IA-16 cdecl word layout.

	.p2align 1
DEFINE_COMPILERRT_FUNCTION(__lshrsi3)
	pushw	%bp
	movw	%sp, %bp
	movw	IA16_ARG0(%bp), %ax
	movw	IA16_ARG0+2(%bp), %dx
	movw	IA16_ARG0+4(%bp), %cx
	jcxz	LOCAL_LABEL(done)
LOCAL_LABEL(loop):
	shrw	%dx
	rcrw	%ax
	loop	LOCAL_LABEL(loop)
LOCAL_LABEL(done):
	popw	%bp
	IA16_RETURN
END_COMPILERRT_FUNCTION(__lshrsi3)

NO_EXEC_STACK_DIRECTIVE
