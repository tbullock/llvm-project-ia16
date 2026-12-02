// REQUIRES: !ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -fsyntax-only %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -emit-obj -o %t.o %s 2>&1 | FileCheck %s --check-prefix=MISSING
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -S -o %t.s %s 2>&1 | FileCheck %s --check-prefix=MISSING
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -flto -c %s -o %t.full.bc
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -flto=thin -c %s -o %t.thin.bc
// IR: target triple = "ia16-pc-dos-elf"
// IR: define{{.*}} i16 @entry(
// MISSING: No available targets are compatible with triple "ia16-pc-dos-elf"
_Static_assert(sizeof(int) == 2, "IA16 frontend remains available");
int entry(void) { return 7; }
