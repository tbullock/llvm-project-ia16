// REQUIRES: ia16-registered-target
// RUN: not %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o /dev/null -O0 -DCOMPOUND %s 2>&1 | FileCheck %s
// RUN: not %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o /dev/null -O2 -DCOMPOUND %s 2>&1 | FileCheck %s
// RUN: not %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o /dev/null -Os %s 2>&1 | FileCheck %s
// CHECK: IA-16 narrow allocated object exceeds 32767 bytes
#ifdef COMPOUND
void *p = (char[32768]){0};
#else
#define S1 "x"
#define S2 S1 S1
#define S4 S2 S2
#define S8 S4 S4
#define S16 S8 S8
#define S32 S16 S16
#define S64 S32 S32
#define S128 S64 S64
#define S256 S128 S128
#define S512 S256 S256
#define S1024 S512 S512
#define S2048 S1024 S1024
#define S4096 S2048 S2048
#define S8192 S4096 S4096
#define S16384 S8192 S8192
const char *p = S16384 S16384;
#endif
