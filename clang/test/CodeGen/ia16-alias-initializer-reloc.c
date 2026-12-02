// REQUIRES: ia16-registered-target
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=small -S %s -o - | FileCheck %s
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=small -c %s -o %t.o
// RUN: ld.lld -m elf_i386 -N -T %S/../../../lld/ELF/IA16/ia16-small.ld -o %t.elf %t.o

void target(void) {}
void alias(void) __attribute__((alias("target")));
void (*code_ptr)(void) = alias;
void _start(void) { code_ptr(); }

// CHECK: code_ptr:
// CHECK: .reloc {{.*}}, R_386_16, alias
// CHECK-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// CHECK: .globl alias
// CHECK-NEXT: .type alias,@function
// CHECK-NEXT: alias = target
