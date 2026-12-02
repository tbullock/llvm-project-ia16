// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i80286 \
// RUN:   -target-feature +protected-mode -mcmodel=medium -O0 -S \
// RUN:   -mllvm -verify-machineinstrs -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i80286 \
// RUN:   -target-feature +protected-mode -mcmodel=medium -O2 -S \
// RUN:   -mllvm -verify-machineinstrs -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i80286 \
// RUN:   -target-feature +protected-mode -mcmodel=medium -Os -S \
// RUN:   -mllvm -verify-machineinstrs -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i80286 \
// RUN:   -target-feature +protected-mode -mcmodel=medium -O2 -emit-obj \
// RUN:   -mllvm -verify-machineinstrs -o %t %s
// RUN: llvm-readobj --relocations %t | FileCheck %s --check-prefix=RELOC
// RUN: llvm-objdump -dr --triple=ia16-pc-dos-elf --mcpu=i80286 %t | \
// RUN:   FileCheck %s --check-prefix=ENC

typedef int (__far *far_fn)(int);

extern int __far protected_callee(int);
extern void near_helper(void) __near;
volatile int near_counter;

__attribute__((noinline)) int __far direct_control(int value) {
  return protected_callee(value) + 1;
}

__attribute__((noinline)) int __far indirect_control(far_fn fn, int value) {
  return fn(value) + 2;
}

void __attribute__((interrupt)) protected_interrupt(void) {
  __asm__ volatile("" ::: "ax", "bx", "cx", "dx", "si", "di", "es");
  ++near_counter;
  near_helper();
}

// CHECK-LABEL: direct_control:
// CHECK: .reloc {{.*}}, R_386_OFF16, protected_callee
// CHECK: .reloc {{.*}}, R_386_SEL16, protected_callee
// CHECK: lretw

// CHECK-LABEL: indirect_control:
// CHECK: lcallw *{{.*}}
// CHECK: lretw

// CHECK-LABEL: protected_interrupt:
// CHECK: pushw %ax
// CHECK-NEXT: pushw %ds
// CHECK: pushw %bp
// CHECK: movw %sp, %bp
// CHECK: cld
// CHECK: .reloc {{.*}}, R_386_SEL16, __ia16_data_base
// CHECK: movw %ax, %ds
// CHECK-DAG: movw %bx, [[BX:-[0-9]+]](%bp)
// CHECK-DAG: movw %cx, [[CX:-[0-9]+]](%bp)
// CHECK-DAG: movw %dx, [[DX:-[0-9]+]](%bp)
// CHECK-DAG: movw %si, [[SI:-[0-9]+]](%bp)
// CHECK-DAG: movw %di, [[DI:-[0-9]+]](%bp)
// CHECK-DAG: movw %es, [[ES:-[0-9]+]](%bp)
// CHECK: near_counter
// CHECK: callw near_helper
// CHECK-DAG: movw [[BX]](%bp), %bx
// CHECK-DAG: movw [[CX]](%bp), %cx
// CHECK-DAG: movw [[DX]](%bp), %dx
// CHECK-DAG: movw [[SI]](%bp), %si
// CHECK-DAG: movw [[DI]](%bp), %di
// CHECK-DAG: movw [[ES]](%bp), %es
// CHECK: popw %bp
// CHECK-NEXT: popw %ds
// CHECK-NEXT: popw %ax
// CHECK-NEXT: iretw

// RELOC: R_386_OFF16 protected_callee
// RELOC-NEXT: {{.*}} R_386_SEL16 protected_callee
// RELOC: R_386_SEL16 __ia16_data_base
// RELOC-NOT: R_386_SEG16

// ENC: 9a 00 00 00 00 lcallw
// ENC: 36 ff 5e {{[0-9a-f][0-9a-f]}} lcallw
// ENC: 1e pushw %ds
// ENC: 1f popw %ds
// ENC: cf iretw
