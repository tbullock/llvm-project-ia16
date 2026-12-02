// REQUIRES: ia16-registered-target
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -O2 -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-tiny-O2.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=tiny -Os -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-tiny-Os.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=small -O2 -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-small-O2.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=small -Os -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-small-Os.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=medium -O2 -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-medium-O2.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=medium -Os -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-medium-Os.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=compact -O2 -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-compact-O2.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=compact -Os -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-compact-Os.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=large -O2 -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-large-O2.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=large -Os -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-large-Os.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=huge -O2 -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-huge-O2.o
// RUN: %clang -target ia16-pc-dos-elf -march=i8086 -mcmodel=huge -Os -ffreestanding -fno-builtin -mllvm -verify-machineinstrs -c %s -o %t-huge-Os.o
// Range narrowing of the 1..255 loop makes constant decimal division
// create byte high-half multiplies. IA-16 must legalize them through a word
// product before instruction selection, in every real-mode memory model.

extern void consume(const char *);

void batch(void) {
  char number[4];
  for (unsigned i = 1; i <= 255; ++i) {
    unsigned hundreds = i / 100;
    unsigned tens = (i / 10) % 10;
    char *out = number;
    if (hundreds) *out++ = (char)('0' + hundreds);
    if (hundreds || tens) *out++ = (char)('0' + tens);
    *out++ = (char)('0' + i % 10);
    *out = 0;
    consume(number);
  }
}
