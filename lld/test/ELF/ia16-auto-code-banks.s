# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj %s -o %t.o
# RUN: ld.lld -m elf_i386 -N --emit-relocs --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.o -o %t
# RUN: llvm-readelf -SW -s -x .data -x .text %t | FileCheck %s
# RUN: llvm-readelf -SW -r %t | FileCheck %s --check-prefix=RETAIN
# RUN: ld.lld -m elf_i386 -N --emit-relocs --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.o -o %t.again
# RUN: cmp %t %t.again
# RUN: ld.lld -m elf_i386 -N --emit-relocs --ia16-auto-code-banks --gc-sections -u pointers -T %S/../../ELF/IA16/ia16-medium.ld %t.o -o %t.gc
# RUN: llvm-readelf -SW %t.gc | FileCheck %s --check-prefix=GC
# RUN: ld.lld -m elf_i386 -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-large.ld %t.o -o %t.large
# RUN: ld.lld -m elf_i386 -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-huge.ld %t.o -o %t.huge
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-medium.ld %t.o -o %t.off 2>&1 | FileCheck %s --check-prefix=OFF
# RUN: not ld.lld -m elf_i386 -r --ia16-auto-code-banks %t.o -o %t.r 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 --icf=all --ia16-auto-code-banks %t.o -o %t.icf 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-small.ld %t.o -o %t.small 2>&1 | FileCheck %s --check-prefix=SCRIPT

# The three equal-sized payload functions use deterministic input-order ties.
# _start stays primary. Dead code participates only without GC.
# CHECK: .text {{.*}} 00000010 {{.*}} AX
# CHECK: .ia16.code.0001 {{.*}} 00009c60 {{.*}} AX
# CHECK: .ia16.code.0002 {{.*}} 000138a0 {{.*}} AX
# CHECK: .ia16.code.0003 {{.*}} 0001d4e0 {{.*}} AX
# CHECK: .rel.text
# CHECK-DAG: 00000020 40000 FUNC GLOBAL DEFAULT {{.*}} alpha
# CHECK-DAG: 00009c60 40000 FUNC GLOBAL DEFAULT {{.*}} beta
# CHECK-DAG: 000138a0 40000 FUNC GLOBAL DEFAULT {{.*}} gamma
# CHECK: Hex dump of section '.data':
# CHECK-NEXT: 0x00000001 10000100 0000c609 00008a13
# CHECK: Hex dump of section '.text':
# CHECK-NEXT: 0x00000010 9a100001 009a0000 c609cb
# GC: .ia16.code.0001
# GC: .ia16.code.0002
# GC-NOT: .ia16.code.0003
# OFF: IA-16 medium primary code exceeds one 64 KiB segment
# MODE: requires a non-LTO static IA-16 real-mode final link
# SCRIPT: requires a marked medium, large or huge IA-16 script
# Each moved source's cumulative relocation expression must retain its order
# and have a relocation output whose sh_info names that source's actual bank.
# RETAIN: {{\[ *}}[[BANK1:[0-9]+]]{{\]}} .ia16.code.0001
# RETAIN: {{\[ *}}[[BANK2:[0-9]+]]{{\]}} .ia16.code.0002
# RETAIN: .rel.ia16.code.0001 REL {{.*}} I {{[0-9]+}} [[BANK1]] 4
# RETAIN: .rel.ia16.code.0002 REL {{.*}} I {{[0-9]+}} [[BANK2]] 4
# RETAIN: Relocation section '.rel.ia16.code.0001'
# RETAIN: 00009c61 {{.*}} R_386_16
# RETAIN-NEXT: 00009c61 {{.*}} R_386_SUB16
# RETAIN-NEXT: 00009c63 {{.*}} R_386_SEG16
# RETAIN-NEXT: 00009c65 {{.*}} R_386_CODEOFF16
# RETAIN-NEXT: 00009c67 {{.*}} R_386_CODESEG16
# RETAIN: Relocation section '.rel.ia16.code.0002'
# RETAIN: 000138a1 {{.*}} R_386_16
# RETAIN-NEXT: 000138a1 {{.*}} R_386_SUB16
# RETAIN-NEXT: 000138a3 {{.*}} R_386_SEG16
# RETAIN-NEXT: 000138a5 {{.*}} R_386_CODEOFF16
# RETAIN-NEXT: 000138a7 {{.*}} R_386_CODESEG16

.section .text,"ax",@progbits
.globl _start
_start:
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, alpha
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

.section .data,"aw",@progbits
.globl pointers
pointers:
  .short 0
  .reloc .-2, R_386_CODEOFF16, alpha
  .short 0
  .reloc .-2, R_386_CODESEG16, alpha
  .short 0
  .reloc .-2, R_386_CODEOFF16, beta
  .short 0
  .reloc .-2, R_386_CODESEG16, beta
  .short 0
  .reloc .-2, R_386_CODEOFF16, gamma
  .short 0
  .reloc .-2, R_386_CODESEG16, gamma

.section .text.alpha,"ax",@progbits
.p2align 4
.globl alpha
.type alpha,@function
alpha:
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, beta
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .fill 39995, 1, 0xcb
.size alpha, .-alpha

.section .text.beta,"ax",@progbits
.p2align 4
.globl beta
.type beta,@function
beta:
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, gamma
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_CODEOFF16, alpha
  .short 0
  .reloc .-2, R_386_CODESEG16, alpha
  .fill 39991, 1, 0xcb
.size beta, .-beta

.section .fartext.gamma,"ax",@progbits
.p2align 4
.globl gamma
.type gamma,@function
gamma:
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, alpha
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_CODEOFF16, beta
  .short 0
  .reloc .-2, R_386_CODESEG16, beta
  .fill 39991, 1, 0xcb
.size gamma, .-gamma

.section .text.dead,"ax",@progbits
.p2align 4
.globl dead
.type dead,@function
dead:
  .fill 40000, 1, 0xcb
.size dead, .-dead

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
