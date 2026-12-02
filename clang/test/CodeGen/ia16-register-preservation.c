// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O1 \
// RUN:   -mllvm -verify-machineinstrs -S -o - %s | FileCheck %s

void clobber_call_used(void) {
  __asm__ volatile("" : : : "ax", "bx", "cx", "dx");
}

void clobber_call_saved(void) {
  __asm__ volatile("" : : : "si", "di", "es");
}

// BX is call-used and therefore needs no save or restore.
// CHECK-LABEL: clobber_call_used:
// CHECK-NOT:   pushw %bx
// CHECK-NOT:   popw %bx
// CHECK:       retw

// SI, DI, and ES are call-saved even when their only modification is an
// explicit inline-assembly clobber.
// CHECK-LABEL: clobber_call_saved:
// CHECK:       movw %si, [[SI_SLOT:-[0-9]+\(%bp\)]]
// CHECK:       movw %di, [[DI_SLOT:-[0-9]+\(%bp\)]]
// CHECK:       movw %es, [[ES_SLOT:-[0-9]+\(%bp\)]]
// CHECK:       movw [[ES_SLOT]], %es
// CHECK:       movw [[DI_SLOT]], %di
// CHECK:       movw [[SI_SLOT]], %si
// CHECK:       retw
