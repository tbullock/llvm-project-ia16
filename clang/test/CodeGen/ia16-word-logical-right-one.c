// REQUIRES: ia16-registered-target
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -O0 -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.O0.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.O0.o | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -O1 -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.O1.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.O1.o | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -O2 -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.O2.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.O2.o | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -Os -ffreestanding -mllvm -verify-machineinstrs -c %s -o %t.Os.o
// RUN: llvm-objdump -d --triple=ia16-pc-dos-elf --mcpu=i8086 %t.Os.o | FileCheck %s
// CHECK-LABEL: <logical_right_one_words>:
// CHECK-COUNT-15: d1 {{[26ae][89a-f]}}{{.*}}shrw
// Each volatile source/store is observable, preserving fifteen literal-one
// operations. The unchanged native byte-word driver checks actual values.
void logical_right_one_words(volatile unsigned short *src, volatile unsigned short *dst) {
  dst[0] = (unsigned short)(src[0] >> 1);
  dst[1] = (unsigned short)(src[1] >> 1);
  dst[2] = (unsigned short)(src[2] >> 1);
  dst[3] = (unsigned short)(src[3] >> 1);
  dst[4] = (unsigned short)(src[4] >> 1);
  dst[5] = (unsigned short)(src[5] >> 1);
  dst[6] = (unsigned short)(src[6] >> 1);
  dst[7] = (unsigned short)(src[7] >> 1);
  dst[8] = (unsigned short)(src[8] >> 1);
  dst[9] = (unsigned short)(src[9] >> 1);
  dst[10] = (unsigned short)(src[10] >> 1);
  dst[11] = (unsigned short)(src[11] >> 1);
  dst[12] = (unsigned short)(src[12] >> 1);
  dst[13] = (unsigned short)(src[13] >> 1);
  dst[14] = (unsigned short)(src[14] >> 1);
}
