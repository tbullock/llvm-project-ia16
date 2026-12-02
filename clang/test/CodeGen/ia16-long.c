// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O1 \
// RUN:   -mllvm -verify-machineinstrs -S -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O0 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o0.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O2 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o2.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -Os \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.os.o %s

long identity_long(long value) { return value; }
long constant_long(void) { return 0x12345678L; }
long add_long(long left, long right) { return left + right; }
long subtract_long(long left, long right) { return left - right; }
long multiply_long(long left, long right) { return left * right; }
long divide_long(long left, long right) { return left / right; }
unsigned long divide_unsigned_long(unsigned long left, unsigned long right) {
  return left / right;
}
long remainder_long(long left, long right) { return left % right; }
unsigned long remainder_unsigned_long(unsigned long left,
                                      unsigned long right) {
  return left % right;
}
extern long external_long(long, long);
long call_long(long value) { return external_long(value, 5L); }

// A 32-bit scalar is returned in DX:AX, low word first.
// CHECK-LABEL: identity_long:
// CHECK:       movw 4(%bp), %ax
// CHECK:       movw 6(%bp), %dx
// CHECK:       retw

// CHECK-LABEL: constant_long:
// CHECK:       movw $22136, %ax
// CHECK:       movw $4660, %dx
// CHECK:       retw

// CHECK-LABEL: add_long:
// CHECK-DAG:   movw 4(%bp), [[ADD_LOW:%[a-z]+]]
// CHECK-DAG:   movw 8(%bp), %ax
// CHECK-DAG:   movw 6(%bp), [[ADD_HIGH:%[a-z]+]]
// CHECK-DAG:   movw 10(%bp), %dx
// CHECK:       addw [[ADD_LOW]], %ax
// CHECK-NEXT:  adcw [[ADD_HIGH]], %dx
// CHECK:       retw

// CHECK-LABEL: subtract_long:
// CHECK-DAG:   movw 8(%bp), [[SUB_LOW:%[a-z]+]]
// CHECK-DAG:   movw 4(%bp), %ax
// CHECK-DAG:   movw 10(%bp), [[SUB_HIGH:%[a-z]+]]
// CHECK-DAG:   movw 6(%bp), %dx
// CHECK:       subw [[SUB_LOW]], %ax
// CHECK-NEXT:  sbbw [[SUB_HIGH]], %dx
// CHECK:       retw

// 8086 multiplication uses AX times a register and returns DX:AX; it never
// relies on the two-operand IMUL introduced by the 80386.
// CHECK-LABEL: multiply_long:
// CHECK-COUNT-3: mulw
// CHECK-NOT:   imulw
// CHECK:       retw

// CHECK-LABEL: divide_long:
// CHECK:       callw __divsi3
// CHECK:       retw

// CHECK-LABEL: divide_unsigned_long:
// CHECK:       callw __udivsi3
// CHECK:       retw

// CHECK-LABEL: remainder_long:
// CHECK:       callw __modsi3
// CHECK:       retw

// CHECK-LABEL: remainder_unsigned_long:
// CHECK:       callw __umodsi3
// CHECK:       retw

// Arguments are pushed right-to-left, with each 32-bit scalar represented as
// high then low pushes so memory at callee entry remains little-endian.
// CHECK-LABEL: call_long:
// CHECK:       movw $0, [[FIVE_HIGH:%[a-z]+]]
// CHECK-NEXT:  movw $5, [[FIVE_LOW:%[a-z]+]]
// CHECK-NEXT:  movw 6(%bp), [[ARG_HIGH:%[a-z]+]]
// CHECK-NEXT:  movw 4(%bp), [[ARG_LOW:%[a-z]+]]
// CHECK-NEXT:  pushw [[FIVE_HIGH]]
// CHECK-NEXT:  pushw [[FIVE_LOW]]
// CHECK-NEXT:  pushw [[ARG_HIGH]]
// CHECK-NEXT:  pushw [[ARG_LOW]]
// CHECK:       callw external_long
// CHECK:       addw $8,
// CHECK:       retw
