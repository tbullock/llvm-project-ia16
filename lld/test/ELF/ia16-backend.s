# REQUIRES: ia16
# RUN: llvm-mc -triple=ia16-pc-dos-elf -mcpu=i8086 -filetype=obj %s -o %t.o
# RUN: ld.lld -m elf_i386 --entry=entry %t.o -o %t.elf
# RUN: llvm-objdump -d --triple=ia16-pc-dos-elf %t.elf | FileCheck %s
# CHECK: <entry>:
# CHECK: movw
# CHECK: retw
.text
.globl entry
entry:
  movw $7, %ax
  retw
