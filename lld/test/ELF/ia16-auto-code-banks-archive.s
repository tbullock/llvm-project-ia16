# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/root.s -o %t/root.o
# RUN: mkdir -p %t/one %t/two
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/payload.s -o %t/one/payload.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/duplicate.s -o %t/two/payload.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/spare.s -o %t/spare.o
# RUN: rm -f %t/lib.a
# RUN: llvm-ar qc %t/lib.a %t/one/payload.o %t/two/payload.o %t/spare.o
# RUN: llvm-ar s %t/lib.a
# RUN: llvm-ar t %t/lib.a | FileCheck %s --check-prefix=MEMBERS
# RUN: ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/root.o %t/lib.a -o %t/all
# RUN: llvm-readelf -SW -s %t/all | FileCheck %s --check-prefix=ALL
# RUN: ld.lld -N --gc-sections --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/root.o %t/lib.a -o %t/gc
# RUN: llvm-readelf -SW -s %t/gc | FileCheck %s --check-prefix=GC
# RUN: mkdir -p %t/another
# RUN: cp %t/root.o %t/another/root.o
# RUN: cp %t/lib.a %t/another/lib.a
# RUN: ld.lld -N --gc-sections --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/another/root.o %t/another/lib.a -o %t/another/gc
# RUN: cmp %t/gc %t/another/gc

# The alias selects its normal archive member. The oversize spare member must
# never enter the link; GC removes dead code from the extracted payload.
# ALL: .ia16.code.0001
# ALL: .ia16.code.0002
# ALL-DAG: alpha
# ALL-DAG: alias
# ALL-DAG: dead
# ALL-NOT: spare
# GC: .ia16.code.0001
# GC-NOT: .ia16.code.0002
# GC-DAG: alpha
# GC-DAG: alias
# GC-DAG: beta
# GC-NOT: dead
# GC-NOT: spare
# MEMBERS: payload.o
# MEMBERS-NEXT: payload.o
# MEMBERS-NEXT: spare.o

#--- root.s
.include "notes.s"
.section .text,"ax",@progbits
.globl _start
_start:
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, alias
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, beta
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  lret
#--- payload.s
.include "notes.s"
.section .text.alpha,"axG",@progbits,alpha,comdat
.globl alpha, alias
.type alpha,@function
alpha:
  .fill 40000, 1, 0xcb
.size alpha, .-alpha
.set alias, alpha
.section .text.dead,"ax",@progbits
.globl dead
.type dead,@function
dead:
  .fill 40000, 1, 0xcb
.size dead, .-dead
#--- duplicate.s
.include "notes.s"
# Both payload.o members enter through different roots. The oversized losing
# COMDAT alpha must be discarded before code-bank capacity is calculated.
.section .text.alpha,"axG",@progbits,alpha,comdat
.globl alpha
.type alpha,@function
alpha:
  .fill 70000, 1, 0xcb
.size alpha, .-alpha
.section .text.beta,"ax",@progbits
.globl beta
.type beta,@function
beta:
  .fill 40000, 1, 0xcb
.size beta, .-beta
#--- spare.s
.include "notes.s"
.section .text.spare,"ax",@progbits
.globl spare
.type spare,@function
spare:
  .fill 70000, 1, 0xcb
.size spare, .-spare
#--- notes.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5, 13, 1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.5"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5, 15, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:real"
.p2align 2
