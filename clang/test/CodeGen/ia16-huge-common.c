// REQUIRES: ia16-registered-target
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -fcommon -mcmodel=small -c %s -o %t.small.o
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-small.ld %t.small.o -o %t.small
// RUN: llvm-readobj --symbols %t.small | FileCheck %s
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -fcommon -mcmodel=huge -c %s -o %t.huge.o
// RUN: ld.lld -m elf_i386 -r %t.huge.o -o %t.partial
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-huge.ld %t.partial -o %t.huge
// RUN: llvm-readobj --symbols %t.huge | FileCheck %s
// CHECK: Name: huge_common
// CHECK: Size: 196610
// CHECK: Section: .hugebss
unsigned char __huge huge_common[196610UL];
void __near _start(void) {}
