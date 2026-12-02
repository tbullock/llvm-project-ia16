// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O0 -emit-obj -mllvm -verify-machineinstrs -o %t %s

// All register saves must use the incoming SS-based frame, even when DS and
// ES are explicitly clobbered. Restores must precede BP restoration and IRET.
void __attribute__((interrupt)) irq_all(void) {
  __asm__ volatile ("" ::: "ax", "bx", "cx", "dx", "si", "di", "ds", "es");
}
// CHECK-LABEL: irq_all:
// CHECK: pushw %bp
// CHECK: movw %sp, %bp
// CHECK: cld
// CHECK-DAG: movw %ax, [[AX:-[0-9]+]](%bp)
// CHECK-DAG: movw %bx, [[BX:-[0-9]+]](%bp)
// CHECK-DAG: movw %cx, [[CX:-[0-9]+]](%bp)
// CHECK-DAG: movw %dx, [[DX:-[0-9]+]](%bp)
// CHECK-DAG: movw %si, [[SI:-[0-9]+]](%bp)
// CHECK-DAG: movw %di, [[DI:-[0-9]+]](%bp)
// CHECK-DAG: movw %ds, [[DS:-[0-9]+]](%bp)
// CHECK-DAG: movw %es, [[ES:-[0-9]+]](%bp)
// CHECK: #APP
// CHECK: #NO_APP
// CHECK-DAG: movw [[AX]](%bp), %ax
// CHECK-DAG: movw [[BX]](%bp), %bx
// CHECK-DAG: movw [[CX]](%bp), %cx
// CHECK-DAG: movw [[DX]](%bp), %dx
// CHECK-DAG: movw [[SI]](%bp), %si
// CHECK-DAG: movw [[DI]](%bp), %di
// CHECK-DAG: movw [[DS]](%bp), %ds
// CHECK-DAG: movw [[ES]](%bp), %es
// CHECK: popw %bp
// CHECK-NEXT: iretw

// A call's register mask must preserve the interrupted caller's volatile
// registers even if the handler does not mention those registers itself.
extern void callee(void) __near;
void __attribute__((interrupt)) irq_call(void) { callee(); }
// CHECK-LABEL: irq_call:
// CHECK-DAG: movw %ax, [[CAX:-[0-9]+]](%bp)
// CHECK-DAG: movw %bx, [[CBX:-[0-9]+]](%bp)
// CHECK-DAG: movw %cx, [[CCX:-[0-9]+]](%bp)
// CHECK-DAG: movw %dx, [[CDX:-[0-9]+]](%bp)
// CHECK-DAG: movw %ds, [[CDS:-[0-9]+]](%bp)
// CHECK: callw callee
// CHECK-DAG: movw [[CAX]](%bp), %ax
// CHECK-DAG: movw [[CBX]](%bp), %bx
// CHECK-DAG: movw [[CCX]](%bp), %cx
// CHECK-DAG: movw [[CDX]](%bp), %dx
// CHECK-DAG: movw [[CDS]](%bp), %ds
// CHECK: iretw

void __attribute__((interrupt)) irq_byte(void) {
  __asm__ volatile ("" ::: "al", "ch");
}
// CHECK-LABEL: irq_byte:
// CHECK-DAG: movw %ax, [[BAX:-[0-9]+]](%bp)
// CHECK-DAG: movw %cx, [[BCX:-[0-9]+]](%bp)
// CHECK: #APP
// CHECK: #NO_APP
// CHECK-DAG: movw [[BAX]](%bp), %ax
// CHECK-DAG: movw [[BCX]](%bp), %cx
// CHECK: iretw

void __attribute__((interrupt)) irq_empty(void) {}
// CHECK-LABEL: irq_empty:
// CHECK: pushw %bp
// CHECK: popw %bp
// CHECK-NEXT: iretw

void ordinary(void) __near {}
// CHECK-LABEL: ordinary:
// CHECK: retw
