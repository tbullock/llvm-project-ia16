// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -O0 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefixes=CHECK,MEDIUM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O0 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefixes=CHECK,LARGE
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O0 -emit-obj -mllvm -verify-machineinstrs -o %t.o %s
// RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=RELOC
// RUN: llvm-objdump -dr --triple=ia16-pc-dos-elf --mcpu=i8086 %t.o | FileCheck %s --check-prefix=ENC

// Compiler-generated direct near-to-far and far-to-far calls.
// Linking and cross-segment execution remain downstream requirements.

extern int __far cdecl_far_target(int, long);
extern int __attribute__((stdcall)) __far stdcall_far_target(int, long);

__attribute__((noinline)) int __far cdecl_far_callee(int a, long b) {
  return a + (int)b;
}

__attribute__((noinline, stdcall)) int __far stdcall_far_callee(int a, long b) {
  return a + (int)b;
}

__attribute__((noinline)) int __near near_to_far_cdecl(int a) {
  return cdecl_far_target(a, 0x12345678L);
}

__attribute__((noinline)) int __near near_to_far_stdcall(int a) {
  return stdcall_far_target(a, 0x12345678L);
}

__attribute__((noinline)) int __far far_to_far_cdecl(int a) {
  return cdecl_far_target(a, 0x12345678L);
}

__attribute__((noinline)) int __far far_to_far_stdcall(int a) {
  return stdcall_far_target(a, 0x12345678L);
}

__attribute__((noinline)) int default_to_far_cdecl(int a) {
  return cdecl_far_target(a, 0x12345678L);
}

// CHECK-LABEL: cdecl_far_callee:
// CHECK: pushw %bp
// CHECK: movw %sp, %bp
// CHECK-DAG: movw 6(%bp),
// CHECK-DAG: movw 8(%bp),
// CHECK-DAG: movw 10(%bp),
// CHECK: popw %bp
// CHECK-NEXT: lretw

// CHECK-LABEL: stdcall_far_callee:
// CHECK: pushw %bp
// CHECK: movw %sp, %bp
// CHECK-DAG: movw 6(%bp),
// CHECK-DAG: movw 8(%bp),
// CHECK-DAG: movw 10(%bp),
// CHECK: popw %bp
// CHECK-NEXT: lretw $6

// CHECK-LABEL: near_to_far_cdecl:
// CHECK: .reloc {{.*}}, R_386_16, cdecl_far_target
// CHECK-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// CHECK: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// CHECK: addw $6, %sp
// CHECK: retw

// CHECK-LABEL: near_to_far_stdcall:
// CHECK: .reloc {{.*}}, R_386_16, stdcall_far_target
// CHECK-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// CHECK: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// CHECK-NOT: addw $6, %sp
// CHECK: retw

// CHECK-LABEL: far_to_far_cdecl:
// CHECK: movw 6(%bp),
// CHECK: .reloc {{.*}}, R_386_16, cdecl_far_target
// CHECK-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// CHECK: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// CHECK: addw $6, %sp
// CHECK: lretw

// CHECK-LABEL: far_to_far_stdcall:
// CHECK: movw 6(%bp),
// CHECK: .reloc {{.*}}, R_386_16, stdcall_far_target
// CHECK-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// CHECK: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// CHECK-NOT: addw $6, %sp
// CHECK: lretw

// MEDIUM-LABEL: default_to_far_cdecl:
// MEDIUM: movw 6(%bp),
// MEDIUM: addw $6, %sp
// MEDIUM: lretw
// LARGE-LABEL: default_to_far_cdecl:
// LARGE: movw 6(%bp),
// LARGE: addw $6, %sp
// LARGE: lretw

// RELOC: R_386_16 cdecl_far_target
// RELOC-NEXT: {{.*}} R_386_SUB16 __ia16_code_base
// RELOC-NEXT: {{.*}} R_386_SEG16 __ia16_code_base
// RELOC: R_386_16 stdcall_far_target
// RELOC-NEXT: {{.*}} R_386_SUB16 __ia16_code_base
// RELOC-NEXT: {{.*}} R_386_SEG16 __ia16_code_base

// ENC: 9a 00 00 00 00 lcallw
// ENC-NEXT: {{.*}} R_386_16 cdecl_far_target
// ENC-NEXT: {{.*}} R_386_SUB16 __ia16_code_base
// ENC-NEXT: {{.*}} R_386_SEG16 __ia16_code_base
// ENC: 9a 00 00 00 00 lcallw
// ENC-NEXT: {{.*}} R_386_16 stdcall_far_target
// ENC-NEXT: {{.*}} R_386_SUB16 __ia16_code_base
// ENC-NEXT: {{.*}} R_386_SEG16 __ia16_code_base
