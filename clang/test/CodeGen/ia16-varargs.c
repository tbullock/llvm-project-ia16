// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O1 \
// RUN:   -mllvm -verify-machineinstrs -S -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 \
// RUN:   -mcmodel=large -O1 -mllvm -verify-machineinstrs -S -o - %s \
// RUN:   | FileCheck %s --check-prefix=LARGE
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O0 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o0.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O2 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o2.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -Os \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.os.o %s

typedef __builtin_va_list va_list;

int first_int(int marker, ...) {
  va_list ap;
  __builtin_va_start(ap, marker);
  int value = __builtin_va_arg(ap, int);
  __builtin_va_end(ap);
  return value;
}

long first_long(int marker, ...) {
  va_list ap;
  __builtin_va_start(ap, marker);
  long value = __builtin_va_arg(ap, long);
  __builtin_va_end(ap);
  return value;
}

extern long variadic_long(int marker, ...);
long call_variadic(void) { return variadic_long(1, 0x12345678L); }

int copied_int(int marker, ...) {
  va_list ap, copy;
  __builtin_va_start(ap, marker);
  __builtin_va_copy(copy, ap);
  int value = __builtin_va_arg(copy, int);
  __builtin_va_end(copy);
  __builtin_va_end(ap);
  return value;
}

// The near return address is followed by the fixed marker word, so the first
// unnamed argument starts at entry-stack offset four and BP-relative offset
// six after the frame pointer is established.
// CHECK-LABEL: first_int:
// CHECK:       movw 6(%bp), %ax
// CHECK:       retw

// A large-model va_list stores a far SS:offset pointer. Check both word stores,
// not just the segment register used to address the va_list object.
// LARGE-LABEL: first_int:
// LARGE:       movw %ss,
// LARGE-COUNT-2: movw {{.*}}, %es:({{%[a-z]+}})
// LARGE:       movw %es:{{.*}}, %ax
// LARGE:       lretw

// va_copy reads and writes both words between the full-width va_start and the
// later va_arg load.
// LARGE-LABEL: copied_int:
// LARGE:       movw %ss,
// LARGE-COUNT-2: movw {{.*}}, %es:({{%[a-z]+}})
// LARGE-COUNT-2: movw %es:({{%[a-z]+}}), {{%[a-z]+}}
// LARGE-COUNT-2: movw {{.*}}, %es:({{%[a-z]+}})
// LARGE:       movw %es:{{.*}}, %ax
// LARGE:       lretw

// CHECK-LABEL: first_long:
// CHECK:       movw 8(%bp), %dx
// CHECK:       movw 6(%bp), %ax
// CHECK:       retw

// A variadic call uses the same right-to-left word layout as an ordinary
// cdecl call, including high-then-low pushes for a 32-bit value.
// CHECK-LABEL: call_variadic:
// CHECK:       movw $4660, [[HIGH:%[a-z]+]]
// CHECK-NEXT:  movw $22136, [[LOW:%[a-z]+]]
// CHECK-NEXT:  movw $1, [[COUNT:%[a-z]+]]
// CHECK-NEXT:  pushw [[HIGH]]
// CHECK-NEXT:  pushw [[LOW]]
// CHECK-NEXT:  pushw [[COUNT]]
// CHECK:       callw variadic_long
// CHECK:       addw $6,
// CHECK:       retw
