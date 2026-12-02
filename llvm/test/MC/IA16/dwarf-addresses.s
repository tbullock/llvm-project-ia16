# REQUIRES: ia16-registered-target
# RUN: llvm-mc -g -dwarf-version=5 -filetype=obj -triple ia16-unknown-none-elf %s -o %t.o
# RUN: llvm-dwarfdump --debug-info %t.o | FileCheck %s --check-prefix=CU
# RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=RELOC --implicit-check-not=R_386_16
# CU: addr_size = 0x04
# RELOC: R_386_32 .text
# RELOC: R_386_32 .code2

.code16
.text
.globl _start
_start:
  retw
.section .code2,"ax",@progbits
.globl second
second:
  lretw
