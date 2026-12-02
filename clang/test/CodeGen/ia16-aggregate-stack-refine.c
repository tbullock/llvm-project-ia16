// REQUIRES: ia16-registered-target
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=small -O2 -mllvm -verify-machineinstrs -c %s -o %t.small.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=medium -O2 -mllvm -verify-machineinstrs -c %s -o %t.medium.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -O2 -mllvm -verify-machineinstrs -c %s -o %t.compact.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=large -O2 -mllvm -verify-machineinstrs -c %s -o %t.large.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=huge -O2 -mllvm -verify-machineinstrs -c %s -o %t.huge.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -march=i286 -mprotected-mode -mcmodel=small -O2 -mllvm -verify-machineinstrs -c %s -o %t.protected-small.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -march=i286 -mprotected-mode -mcmodel=medium -O2 -mllvm -verify-machineinstrs -c %s -o %t.protected-medium.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -march=i286 -mprotected-mode -mcmodel=compact -O2 -mllvm -verify-machineinstrs -c %s -o %t.protected-compact.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -march=i286 -mprotected-mode -mcmodel=large -O2 -mllvm -verify-machineinstrs -c %s -o %t.protected-large.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -march=i286 -mprotected-mode -mcmodel=huge -O2 -mllvm -verify-machineinstrs -c %s -o %t.protected-huge.o
// Ordinary C, matching the retained application's struct-by-value transform.
// No explicit segmented qualifiers or casts change its ABI/aggregate behavior.
struct packet { unsigned char bytes[5]; short small;
                unsigned long word; unsigned long long wide; };
struct packet transform(struct packet p, int delta) {
  unsigned i;
  for (i=0;i<5;++i) p.bytes[i]=(unsigned char)(p.bytes[i]+delta);
  p.small=(short)(p.small-delta);
  p.word^=0x55aa55aaUL;
  p.wide+=0x100000001ULL;
  return p;
}
