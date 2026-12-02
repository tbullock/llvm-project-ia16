// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "../assembly.h"
#include "abi-asm.h"
#if defined(__IA16_PROTECTED_MODE__) && !defined(IA16_STACK_FAILURE_HOOK)
#error Protected IA16 stack guard requires a platform failure hook
#endif

// void __ia16_check_stack_extent(uint64_t count, uint64_t element_bytes,
//                               unsigned alignment, unsigned call_headroom);
// Floor and reserve are absolute SS-relative linker policy values. Use the
// live SP inside the guard, conservatively retaining its argument/return/BP
// overhead as additional space after it returns. No memory or library calls.
DEFINE_COMPILERRT_FUNCTION(__ia16_check_stack_extent)
        pushw %bp
        movw %sp, %bp
        movw IA16_ARG0+16(%bp), %cx
        testw %cx, %cx
        je LOCAL_LABEL(fail)
        movw %cx, %ax
        decw %ax
        testw %cx, %ax
        jne LOCAL_LABEL(fail)
        // A zero count or element extent has a zero product even when the
        // other uint64_t operand is large. Still validate alignment/budget.
        movw IA16_ARG0(%bp), %ax
        orw IA16_ARG0+2(%bp), %ax
        orw IA16_ARG0+4(%bp), %ax
        orw IA16_ARG0+6(%bp), %ax
        je LOCAL_LABEL(zero)
        movw IA16_ARG0+8(%bp), %ax
        orw IA16_ARG0+10(%bp), %ax
        orw IA16_ARG0+12(%bp), %ax
        orw IA16_ARG0+14(%bp), %ax
        je LOCAL_LABEL(zero)
        movw IA16_ARG0+2(%bp), %ax
        orw IA16_ARG0+4(%bp), %ax
        orw IA16_ARG0+6(%bp), %ax
        orw IA16_ARG0+10(%bp), %ax
        orw IA16_ARG0+12(%bp), %ax
        orw IA16_ARG0+14(%bp), %ax
        jne LOCAL_LABEL(fail)
        movw IA16_ARG0(%bp), %ax
        mulw IA16_ARG0+8(%bp)
        testw %dx, %dx
        jne LOCAL_LABEL(fail)
        // The object must fit the signed16 pointer index domain. The
        // rounded reservation can be larger than the source object.
        cmpw $32767, %ax
        ja LOCAL_LABEL(fail)
        movw %ax, %bx
        // Match the caller's two-byte extent round-up before SP alignment.
        addw $1, %bx
        jc LOCAL_LABEL(fail)
        andw $0xfffe, %bx
        jmp LOCAL_LABEL(budget)
LOCAL_LABEL(zero):
        xorw %bx, %bx
LOCAL_LABEL(budget):
        negw %cx
        movw %sp, %ax
        subw %bx, %ax
        jc LOCAL_LABEL(fail)
        andw %cx, %ax
        movw $__ia16_stack_floor, %dx
        addw $__ia16_stack_reserve, %dx
        jc LOCAL_LABEL(fail)
        addw IA16_ARG0+18(%bp), %dx
        jc LOCAL_LABEL(fail)
        cmpw %dx, %ax
        jb LOCAL_LABEL(fail)
        popw %bp
        IA16_RETURN
LOCAL_LABEL(fail):
#if defined(IA16_STACK_FAILURE_HOOK)
        // A nonreturning platform hook must not add software stack use. The
        // caller still needs the platform's emergency interrupt headroom.
#if defined(__IA16_CMODEL_MEDIUM__) || defined(__IA16_CMODEL_LARGE__) || defined(__IA16_CMODEL_HUGE__)
        .byte 0xea
        .word 0
#if defined(__IA16_PROTECTED_MODE__)
        .reloc .-2, R_386_OFF16, IA16_STACK_FAILURE_HOOK
        .word 0
        .reloc .-2, R_386_SEL16, IA16_STACK_FAILURE_HOOK
#else
        .reloc .-2, R_386_16, IA16_STACK_FAILURE_HOOK
        .word 0
        .reloc .-2, R_386_SEG16, IA16_STACK_FAILURE_HOOK
#endif
#else
        jmp IA16_STACK_FAILURE_HOOK
#endif
#else
        // rt1 is DOS-only: deterministic abnormal termination, no stack use.
        movw $0x4c7f, %ax
        int $0x21
        cli
LOCAL_LABEL(halt):
        hlt
        jmp LOCAL_LABEL(halt)
#endif
END_COMPILERRT_FUNCTION(__ia16_check_stack_extent)
NO_EXEC_STACK_DIRECTIVE
