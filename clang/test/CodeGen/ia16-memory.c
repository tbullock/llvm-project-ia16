// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O1 \
// RUN:   -mllvm -verify-machineinstrs -S -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O0 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o0.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O2 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o2.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -Os \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.os.o %s

void copy_19(unsigned char *destination, const unsigned char *source) {
  __builtin_memcpy(destination, source, 19);
}

void fill_19(unsigned char *destination) {
  __builtin_memset(destination, 0x5a, 19);
}

void move_19(unsigned char *destination, const unsigned char *source) {
  __builtin_memmove(destination, source, 19);
}

// The 32-bit size_t count occupies two words. Right-to-left cdecl passes
// count high, count low, source/value, then destination: eight bytes total.
// CHECK-LABEL: copy_19:
// CHECK:       movw $0, [[COPY_HIGH:%[a-z]+]]
// CHECK-NEXT:  movw $19, [[COPY_LOW:%[a-z]+]]
// CHECK-NEXT:  movw 6(%bp), [[COPY_SOURCE:%[a-z]+]]
// CHECK-NEXT:  movw 4(%bp), [[COPY_DEST:%[a-z]+]]
// CHECK-NEXT:  pushw [[COPY_HIGH]]
// CHECK-NEXT:  pushw [[COPY_LOW]]
// CHECK-NEXT:  pushw [[COPY_SOURCE]]
// CHECK-NEXT:  pushw [[COPY_DEST]]
// CHECK-NEXT:  callw memcpy
// CHECK-NEXT:  addw $8, %sp
// CHECK:       retw

// The byte fill operand is promoted to a complete 16-bit C argument slot.
// CHECK-LABEL: fill_19:
// CHECK:       movw $0, [[FILL_HIGH:%[a-z]+]]
// CHECK-NEXT:  movw $19, [[FILL_LOW:%[a-z]+]]
// CHECK-NEXT:  movw $90, [[FILL_VALUE:%[a-z]+]]
// CHECK-NEXT:  movw 4(%bp), [[FILL_DEST:%[a-z]+]]
// CHECK-NEXT:  pushw [[FILL_HIGH]]
// CHECK-NEXT:  pushw [[FILL_LOW]]
// CHECK-NEXT:  pushw [[FILL_VALUE]]
// CHECK-NEXT:  pushw [[FILL_DEST]]
// CHECK-NEXT:  callw memset
// CHECK-NEXT:  addw $8, %sp
// CHECK:       retw

// CHECK-LABEL: move_19:
// CHECK:       movw $0, [[MOVE_HIGH:%[a-z]+]]
// CHECK-NEXT:  movw $19, [[MOVE_LOW:%[a-z]+]]
// CHECK-NEXT:  movw 6(%bp), [[MOVE_SOURCE:%[a-z]+]]
// CHECK-NEXT:  movw 4(%bp), [[MOVE_DEST:%[a-z]+]]
// CHECK-NEXT:  pushw [[MOVE_HIGH]]
// CHECK-NEXT:  pushw [[MOVE_LOW]]
// CHECK-NEXT:  pushw [[MOVE_SOURCE]]
// CHECK-NEXT:  pushw [[MOVE_DEST]]
// CHECK-NEXT:  callw memmove
// CHECK-NEXT:  addw $8, %sp
// CHECK:       retw
