// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i80286 \
// RUN:   -target-feature +protected-mode -mcmodel=large -O2 -S -o - %s | \
// RUN:   FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i80286 \
// RUN:   -target-feature +protected-mode -mcmodel=large -O2 -emit-obj -o %t %s
// RUN: llvm-readobj --relocations %t | FileCheck %s --check-prefix=OBJ
// RUN: llvm-readobj --sections --section-data %t | \
// RUN:   FileCheck %s --check-prefix=DATA

typedef unsigned short u16;
typedef u16 __far *far_u16p;
typedef int (__far *far_fnp)(int);

u16 __far protected_data __attribute__((section(".far.data"))) = 0x1234;
u16 __far protected_array[4] __attribute__((section(".far.array")));

__attribute__((noinline)) int __far protected_target(int value) {
  return value + 7;
}

far_u16p initialized_data = &protected_data;
far_u16p initialized_field = &protected_array[2];
far_fnp initialized_code = &protected_target;

u16 read_protected(void) { return protected_data; }
int call_protected(int value) { return protected_target(value); }

// ASM: .reloc {{.*}}, R_386_OFF16, protected_data
// ASM: .reloc {{.*}}, R_386_SEL16, protected_data
// ASM: .reloc {{.*}}, R_386_OFF16, protected_array
// ASM: .reloc {{.*}}, R_386_SEL16, protected_array
// ASM: .reloc {{.*}}, R_386_OFF16, protected_target
// ASM: .reloc {{.*}}, R_386_SEL16, protected_target
// ASM-NOT: R_386_SEG16

// OBJ: R_386_OFF16 protected_data
// OBJ: R_386_SEL16 protected_data
// OBJ: R_386_OFF16 protected_array
// OBJ: R_386_SEL16 protected_array
// OBJ: R_386_OFF16 protected_target
// OBJ: R_386_SEL16 protected_target
// OBJ-NOT: R_386_SEG16

// DATA: Name: .data
// DATA: SectionData (
// DATA-NEXT: 0000: 00000000 04000000 00000000
