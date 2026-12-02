// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -Os -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -O0 -S -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -O2 -S -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -Os -S -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -O0 -mllvm -verify-machineinstrs -emit-obj -o %t.o %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -O2 -mllvm -verify-machineinstrs -emit-obj -o %t.o %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -Os -mllvm -verify-machineinstrs -emit-obj -o %t.o %s

// 0x1234:0x000f + 17 bytes is linear 0x12360, encoded 0x1236:0.
char __huge *constant(void) { return (char __huge *)0x1234000ful + 17; }
char array_read(void) { return ((char __huge *)0x1234000ful)[17]; }

// IR-LABEL: define{{.*}} @constant(
// IR: ret ptr addrspace(2) inttoptr (i32 305528832 to ptr addrspace(2))
// IR-LABEL: define{{.*}} @array_read(
// IR: load i8, ptr addrspace(2) inttoptr (i32 305528832 to ptr addrspace(2))
// ASM-LABEL: constant:
// ASM: movw $4662, %dx
// ASM-LABEL: array_read:
// ASM: movw $4662,
