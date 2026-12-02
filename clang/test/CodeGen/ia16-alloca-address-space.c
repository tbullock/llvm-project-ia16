// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=tiny -emit-llvm %s -o - | FileCheck %s --check-prefixes=COMMON,NEAR
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=tiny -O0 -mllvm -verify-machineinstrs -c %s -o %t.tiny.O0.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=tiny -O2 -mllvm -verify-machineinstrs -c %s -o %t.tiny.O2.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=tiny -Os -mllvm -verify-machineinstrs -c %s -o %t.tiny.Os.o
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -emit-llvm %s -o - | FileCheck %s --check-prefixes=COMMON,NEAR
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=small -O0 -mllvm -verify-machineinstrs -c %s -o %t.small.O0.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=small -O2 -mllvm -verify-machineinstrs -c %s -o %t.small.O2.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=small -Os -mllvm -verify-machineinstrs -c %s -o %t.small.Os.o
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -emit-llvm %s -o - | FileCheck %s --check-prefixes=COMMON,NEAR
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=medium -O0 -mllvm -verify-machineinstrs -c %s -o %t.medium.O0.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=medium -O2 -mllvm -verify-machineinstrs -c %s -o %t.medium.O2.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=medium -Os -mllvm -verify-machineinstrs -c %s -o %t.medium.Os.o
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -emit-llvm %s -o - | FileCheck %s --check-prefixes=COMMON,FAR
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -O0 -mllvm -verify-machineinstrs -c %s -o %t.compact.O0.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -O2 -mllvm -verify-machineinstrs -c %s -o %t.compact.O2.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -Os -mllvm -verify-machineinstrs -c %s -o %t.compact.Os.o
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -emit-llvm %s -o - | FileCheck %s --check-prefixes=COMMON,FAR
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=large -O0 -mllvm -verify-machineinstrs -c %s -o %t.large.O0.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=large -O2 -mllvm -verify-machineinstrs -c %s -o %t.large.O2.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=large -Os -mllvm -verify-machineinstrs -c %s -o %t.large.Os.o
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -emit-llvm %s -o - | FileCheck %s --check-prefixes=COMMON,HUGE
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=huge -O0 -mllvm -verify-machineinstrs -c %s -o %t.huge.O0.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=huge -O2 -mllvm -verify-machineinstrs -c %s -o %t.huge.O2.o
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=huge -Os -mllvm -verify-machineinstrs -c %s -o %t.huge.Os.o
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O1 -emit-llvm %s -o - | FileCheck %s --check-prefix=LIFETIME
// All models retain public C pointer spaces; only allocation provenance changes.
void escape(void *);
struct payload { unsigned char byte; long word; int tail; };
// COMMON: target datalayout = "{{.*}}-S16-A3"
// COMMON-LABEL: define{{.*}} void @fixed(
// COMMON: alloca i16, align 2, addrspace(3)
// NEAR: addrspacecast ptr addrspace(3) {{.*}} to ptr
// FAR: addrspacecast ptr addrspace(3) {{.*}} to ptr addrspace(1)
// HUGE: addrspacecast ptr addrspace(3) {{.*}} to ptr addrspace(2)
// LIFETIME-LABEL: define{{.*}} void @fixed(
// LIFETIME: call addrspace({{[45]}}) void @llvm.lifetime.start.p3
// LIFETIME: call addrspace({{[45]}}) void @llvm.lifetime.end.p3
void fixed(void) { int local = 23; escape(&local); }
// COMMON-LABEL: define{{.*}} void @aggregate(
// COMMON: alloca %struct.payload{{.*}}, addrspace(3)
void aggregate(void) { struct payload local = {1, -7, 3}; escape(&local); }
// COMMON-LABEL: define{{.*}} void @variable(
// COMMON: call addrspace({{[45]}}) ptr addrspace(3) @llvm.stacksave.p3()
// COMMON: alloca i16, i32 {{.*}}, addrspace(3)
// COMMON: call addrspace({{[45]}}) void @llvm.stackrestore.p3(ptr addrspace(3)
void variable(unsigned long count) { int local[count]; escape(local); }
// COMMON-LABEL: define{{.*}} void @builtins(
// COMMON: alloca i8, i32 {{.*}}, addrspace(3)
// COMMON: alloca i8, i32 {{.*}}, align 16, addrspace(3)
// COMMON: alloca i8, i32 {{.*}}, addrspace(3)
// COMMON: alloca i8, i32 {{.*}}, align 16, addrspace(3)
void builtins(unsigned long count) {
  escape(__builtin_alloca(count));
  escape(__builtin_alloca_with_align(count, 128));
  escape(__builtin_alloca_uninitialized(count));
  escape(__builtin_alloca_with_align_uninitialized(count, 128));
}
