// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O1 \
// RUN:   -mllvm -verify-machineinstrs -S -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O0 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o0.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O2 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o2.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -Os \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.os.o %s

struct one_byte {
  unsigned char value;
};

struct three_bytes {
  unsigned char value[3];
};

struct one_byte identity_one(struct one_byte value) { return value; }
struct three_bytes identity_three(struct three_bytes value) { return value; }

extern struct one_byte external_one(struct one_byte);
extern struct three_bytes external_three(struct three_bytes);

struct one_byte call_one(struct one_byte value) { return external_one(value); }
struct three_bytes call_three(struct three_bytes value) {
  return external_three(value);
}

// One-byte aggregates occupy one complete stack word and return through AX.
// CHECK-LABEL: identity_one:
// CHECK:       movb 4(%bp), %al
// CHECK-NEXT:  movb $0, %ah
// CHECK:       retw

// A three-byte aggregate return receives its near result pointer first and
// returns that pointer in AX after copying the inline source at BP+6.
// CHECK-LABEL: identity_three:
// CHECK:       movw 4(%bp), [[THREE_RESULT:%[a-z]+]]
// The trailing aggregate byte is loaded directly after trunc-store expansion.
// CHECK:       movb 8(%bp),
// CHECK:       movw 6(%bp),
// CHECK:       movw [[THREE_RESULT]], %ax
// CHECK:       retw

// CHECK-LABEL: call_one:
// CHECK:       movb 4(%bp), %al
// CHECK-NEXT:  movb $0, %ah
// CHECK-NEXT:  pushw %ax
// CHECK-NEXT:  callw external_one
// CHECK:       addw $2,
// CHECK:       retw

// The nested call pushes the four-byte rounded by-value source plus its hidden
// near result pointer, and returns the caller's result pointer in AX.
// CHECK-LABEL: call_three:
// CHECK:       callw external_three
// CHECK:       addw $6,
// CHECK:       movw {{%[a-z]+}}, %ax
// CHECK:       retw
