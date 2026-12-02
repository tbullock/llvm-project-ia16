# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj %t/v4.s -o %t/v4.o
# RUN: llvm-mc -triple=i386 -filetype=obj %t/v5.s -o %t/v5.o
# RUN: ld.lld --entry=0 %t/v5.o -o %t/current
# RUN: not ld.lld --entry=0 %t/v5.o %t/v4.o -o %t/mixed 2>&1 | FileCheck %s
# CHECK: IA-16 ABI IA16-ABI:0.4 is incompatible with {{.*}}v5.o (IA16-ABI:0.5)
#--- v4.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5, 13, 1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.4"
.p2align 2
#--- v5.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5, 13, 1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.5"
.p2align 2
