// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -std=c23 -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -std=c23 -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -std=c23 -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -std=c23 -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -std=c23 -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -std=c23 -emit-llvm -o - %s | FileCheck %s --check-prefix=HUGE
// RUN: %clang_cc1 -triple i386-unknown-linux -std=c23 -emit-llvm -o - %s | FileCheck %s --check-prefix=X86
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -std=c23 -S -o - %s | FileCheck %s --check-prefix=ASM-NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -std=c23 -S -o - %s | FileCheck %s --check-prefix=ASM-NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -std=c23 -S -o - %s | FileCheck %s --check-prefix=ASM-NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -std=c23 -S -o - %s | FileCheck %s --check-prefix=ASM-FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -std=c23 -S -o - %s | FileCheck %s --check-prefix=ASM-FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -std=c23 -S -o - %s | FileCheck %s --check-prefix=ASM-FAR
// AST sizeof/offsetof must agree with emitted storage, not just each other.
typedef typeof(nullptr) np_t;
struct pair { np_t first; unsigned int second; };
// NEAR: %struct.pair = type { ptr, i16 }
// FAR: %struct.pair = type { ptr addrspace(1), i16 }
// HUGE: %struct.pair = type { ptr addrspace(2), i16 }
// X86: %struct.pair = type { ptr, i32 }
// NEAR: @next_offset = {{.*}}global i16 2,
// FAR: @next_offset = {{.*}}global i16 4,
// HUGE: @next_offset = {{.*}}global i16 4,
// X86: @next_offset = {{.*}}global i32 4,
unsigned int next_offset = __builtin_offsetof(struct pair, second);
// NEAR: @np_size = {{.*}}global i16 2,
// FAR: @np_size = {{.*}}global i16 4,
// HUGE: @np_size = {{.*}}global i16 4,
// X86: @np_size = {{.*}}global i32 4,
unsigned int np_size = sizeof(np_t);
// NEAR: @value = {{.*}}global ptr null,
// FAR: @value = {{.*}}global ptr addrspace(1) null,
// HUGE: @value = {{.*}}global ptr addrspace(2) null,
// ASM-NEAR: {{^}}value:
// ASM-NEAR-NEXT: .short 0
// ASM-NEAR-NEXT: .size value, 2
// ASM-FAR: {{^}}value:
// ASM-FAR-NEXT: .long 0
// ASM-FAR-NEXT: .size value, 4
np_t value;
// ASM-NEAR: {{^}}pair:
// ASM-NEAR: .zero 4
// ASM-NEAR-NEXT: .size pair, 4
// ASM-FAR: {{^}}pair:
// ASM-FAR: .zero 6
// ASM-FAR-NEXT: .size pair, 6
struct pair pair;
// NEAR-LABEL: define{{.*}} ptr @echo(ptr
// FAR-LABEL: define{{.*}} ptr addrspace(1) @echo(ptr addrspace(1)
// HUGE-LABEL: define{{.*}} ptr addrspace(2) @echo(ptr addrspace(2)
np_t echo(np_t arg) { return arg; }
// NEAR-LABEL: define{{.*}} ptr @null_value(
// NEAR: ret ptr null
// FAR-LABEL: define{{.*}} ptr addrspace(1) @null_value(
// FAR: ret ptr addrspace(1) null
// HUGE-LABEL: define{{.*}} ptr addrspace(2) @null_value(
// HUGE: ret ptr addrspace(2) null
np_t null_value(void) { return nullptr; }
