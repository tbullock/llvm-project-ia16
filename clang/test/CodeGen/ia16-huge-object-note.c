// REQUIRES: ia16-registered-target
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=large -S %s -o - | FileCheck %s --check-prefix=ASM
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=large -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=small -c %s -o %t.small.o
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-small.ld %t.small.o -o %t.small
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=medium -c %s -o %t.medium.o
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-medium.ld %t.medium.o -o %t.medium
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=compact -c %s -o %t.compact.o
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-compact.ld %t.compact.o -o %t.compact
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=large -c %s -o %t.large.o
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-large.ld %t.large.o -o %t.large
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=huge -c %s -o %t.huge.o
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-huge.ld %t.huge.o -o %t.huge
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=tiny -c %s -o %t.tiny.o
// RUN: not ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-tiny.ld %t.tiny.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=TINY
// ASM: .ascii "IA16-HUGE:storage_alias"
// ASM: .ascii "IA16-HUGE:storage"
// ASM: .section .hugebss,"aw",@nobits
// ASM: .zero 196610
// TINY: IA-16 tiny image exceeds one 64 KiB segment
// IR: @storage_alias = {{.*}}alias [196610 x i8], ptr addrspace(2) @storage
volatile unsigned char __huge storage[196610UL];
extern volatile unsigned char __huge storage_alias[196610UL]
    __attribute__((alias("storage")));
void __near _start(void) {}
