# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=65280 --defsym=DATA_SIZE=0 %s -o %t.tiny-limit.o
# RUN: ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-tiny.ld -o %t.tiny-limit %t.tiny-limit.o
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=65281 --defsym=DATA_SIZE=0 %s -o %t.tiny-over.o
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-tiny.ld -o %t.tiny-over %t.tiny-over.o 2>&1 | FileCheck %s --check-prefix=TINY
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=65536 --defsym=DATA_SIZE=0 %s -o %t.code-limit.o
# RUN: ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.code-limit %t.code-limit.o
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=65537 --defsym=DATA_SIZE=0 %s -o %t.code-over.o
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.code-over %t.code-over.o 2>&1 | FileCheck %s --check-prefix=CODE
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=1 --defsym=DATA_SIZE=65535 %s -o %t.data-limit.o
# RUN: ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.data-limit %t.data-limit.o
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=1 --defsym=DATA_SIZE=65536 %s -o %t.data-over.o
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.data-over %t.data-over.o 2>&1 | FileCheck %s --check-prefix=DATA
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=1 --defsym=DATA_SIZE=0 --defsym=FAR_SIZE=65536 %s -o %t.far-limit.o
# RUN: ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.far-limit %t.far-limit.o
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CODE_SIZE=1 --defsym=DATA_SIZE=0 --defsym=FAR_SIZE=65537 %s -o %t.far-over.o
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.far-over %t.far-over.o 2>&1 | FileCheck %s --check-prefix=FAR
# RUN: llvm-mc -triple=i386 -filetype=obj %S/Inputs/ia16-no-entry.s -o %t.no-entry.o
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-tiny.ld -o %t.no-entry-tiny %t.no-entry.o 2>&1 | FileCheck %s --check-prefix=NO-ENTRY-TINY
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.no-entry-small %t.no-entry.o 2>&1 | FileCheck %s --check-prefix=NO-ENTRY-SMALL

# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-compact.ld -o %t.compact-code-over %t.code-over.o 2>&1 | FileCheck %s --check-prefix=COMPACT-CODE
# COMPACT-CODE: error: IA-16 compact code exceeds one 64 KiB segment

# TINY: error: IA-16 tiny image exceeds one 64 KiB segment
# CODE: error: IA-16 small code exceeds one 64 KiB segment
# DATA: error: IA-16 small near data exceeds one 64 KiB segment
# FAR: error: IA-16 small far data exceeds one 64 KiB segment
# NO-ENTRY-TINY: error: IA-16 tiny requires _start
# NO-ENTRY-SMALL: error: IA-16 small requires _start

.section .text,"ax",@progbits
.global _start
_start:
  .space CODE_SIZE, 0x90
.section .bss,"aw",@nobits
  .space DATA_SIZE
.ifndef FAR_SIZE
.set FAR_SIZE, 0
.endif
.section .fardata,"aw",@progbits
  .space FAR_SIZE
