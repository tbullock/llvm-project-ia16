// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=DATAFAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=DATAFAR
// This source references strcmp, not memcmp. Optimizer-created declarations
// must retain the function address space used by the installed runtime.
typedef __SIZE_TYPE__ size_t;
extern int strcmp(const char *, const char *);
int equal(char p[static 4]) { return strcmp(p, "abc") == 0; }
// NEAR: target datalayout = "e-m:e-P4-
// NEAR: call addrspace(4) i16 @memcmp(
// NEAR: declare{{.*}}i16 @memcmp({{.*}}){{.*}}addrspace(4)
// FAR: target datalayout = "e-m:e-P5-
// FAR: call addrspace(5) i16 @memcmp(
// FAR: declare{{.*}}i16 @memcmp({{.*}}){{.*}}addrspace(5)
// DATAFAR: target datalayout = "e-m:e-P5-
// DATAFAR: call addrspace(5) i16 @strcmp(
