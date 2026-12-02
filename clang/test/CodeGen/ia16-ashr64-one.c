// Literal-one arithmetic shift: retain an actual 8086 word SAR-by-one form.
// REQUIRES: ia16-registered-target
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -O0 -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.O0.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.O0.o | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -O1 -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.O1.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.O1.o | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -O2 -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.O2.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.O2.o | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -Os -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.Os.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.Os.o | FileCheck %s

__attribute__((noinline)) long long arithmetic_right_one(long long value) {
  return value >> 1;
}

// CHECK-LABEL: <arithmetic_right_one>:
// CHECK: d1 {{[37bf][89a-f]}}{{.*}}sarw
