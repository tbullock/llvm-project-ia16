// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -O2 -emit-obj -o %t.o %s
// RUN: llvm-readobj --sections --symbols %t.o | FileCheck %s --check-prefix=OBJ
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -DCOUNT=32768 -fsyntax-only -verify=oversized %s

typedef unsigned char u8;
#ifndef COUNT
#define COUNT 32767
#endif

u8 __far boundary[COUNT] __attribute__((section(".far.boundary")));
// oversized-error@-1 {{IA-16 ordinary object exceeds 32767 bytes}}

u8 __near read_first(void) { return boundary[0]; }
u8 __near read_last(void) { return boundary[32766]; }
void __near write_last(u8 value) { boundary[32766] = value; }

// OBJ: Name: .far.boundary
// OBJ: Size: 32767
// OBJ: Name: boundary
// OBJ: Size: 32767
