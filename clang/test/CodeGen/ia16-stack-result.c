// RUN: %clang_cc1 -triple ia16-pc-dos-elf -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -emit-llvm -o - %s | FileCheck %s
// Hidden result buffers retain the SS address space across calls, independently
// of the caller's default data segment. Guest calendar tests exercise the
// generated 64-bit helper calls with DS different from SS.
long long wide_result(long long value) { return value; }
// CHECK-LABEL: define{{.*}} void @wide_result(
// CHECK-SAME: ptr addrspace(3){{.*}} sret(i64)
struct result { int words[9]; };
struct result aggregate_result(struct result value) { return value; }
// CHECK-LABEL: define{{.*}} void @aggregate_result(
// CHECK-SAME: ptr addrspace(3){{.*}} sret(%struct.result)
