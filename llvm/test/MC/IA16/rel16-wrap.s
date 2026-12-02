# REQUIRES: ia16-registered-target, x86-registered-target
# RUN: split-file %s %t
# RUN: llvm-mc -triple=ia16-unknown-none-elf -mcpu=i8086 -filetype=obj %t/within.s -o %t/within.o
# RUN: llvm-objdump -s -j .text %t/within.o | FileCheck %s --check-prefix=BYTES
# RUN: not llvm-mc -triple=i386 -mattr=+16bit-mode -filetype=obj %t/within.s -o /dev/null 2>&1 | FileCheck %s --check-prefix=GENERIC
# RUN: llvm-mc -triple=ia16-unknown-none-elf -mcpu=i8086 -filetype=obj %t/minimum.s -o %t/minimum.o
# RUN: not llvm-mc -triple=ia16-unknown-none-elf -mcpu=i8086 -filetype=obj %t/overflow.s -o /dev/null 2>&1 | FileCheck %s --check-prefix=OVER
# RUN: not llvm-mc -triple=ia16-unknown-none-elf -mcpu=i8086 -filetype=obj %t/short.s -o /dev/null 2>&1 | FileCheck %s --check-prefix=SHORT
# BYTES: 0000 e8409c
# BYTES: 9c40 909090e8 ba63c3
# GENERIC: error: value of 40000 is too large for field of 2 bytes
# GENERIC: error: value of -40006 is too large for field of 2 bytes
# OVER: error: value of -65537 is too large for field of 2 bytes
# OVER: error: value of 65536 is too large for field of 2 bytes
# SHORT: error: value of {{.*}} is too large for field of 1 byte

#--- within.s
.text
.code16
first:
 callw last
 .space 40000, 0x90
last:
 callw first
 retw
#--- minimum.s
.text
.code16
first:
 .space 65533, 0x90
 callw first
#--- overflow.s
.text
.code16
first:
 .space 65534, 0x90
 callw first
 callw last
 .space 65536, 0x90
last:
 retw
#--- short.s
.text
.code16
 je distant
 .space 256, 0x90
distant:
 retw
