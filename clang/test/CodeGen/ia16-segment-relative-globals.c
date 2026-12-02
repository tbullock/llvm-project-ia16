// REQUIRES: ia16-registered-target
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=small -O0 -c %s -o %t.small.o
// RUN: llvm-readelf -r %t.small.o | FileCheck %s --check-prefix=SMALL
// RUN: %clang -target ia16-pc-dos-elf -ffreestanding -mcmodel=tiny -O0 -c %s -o %t.tiny.o
// RUN: llvm-readelf -r %t.tiny.o | FileCheck %s --check-prefix=TINY --implicit-check-not=R_386_SUB16

// SMALL: Relocation section '.rel.text'
// SMALL: R_386_16 {{.*}} value
// SMALL: Relocation section '.rel.data'
// SMALL: R_386_16 {{.*}} value
// SMALL: R_386_16 {{.*}} target
// SMALL-NEXT: {{.*}} R_386_SUB16 {{.*}} __ia16_code_base
// SMALL: R_386_16 {{.*}} target
// SMALL-NEXT: {{.*}} R_386_SUB16 {{.*}} __ia16_code_base
// SMALL: R_386_16 {{.*}} target
// SMALL-NEXT: {{.*}} R_386_SUB16 {{.*}} __ia16_code_base

// TINY: Relocation section '.rel.text'
// TINY: R_386_16 {{.*}} value
// TINY: Relocation section '.rel.data'
// TINY: R_386_16 {{.*}} value
// TINY: R_386_16 {{.*}} target
// TINY: R_386_16 {{.*}} target
// TINY: R_386_16 {{.*}} target

unsigned char value = 7;
unsigned char *data_ptr = &value;
void target(void) {}
void (*code_ptr)(void) = target;
void (*const code_table[2])(void) = {target, target};
void _start(void) { value = 9; }
