// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -emit-llvm -o - %s | FileCheck %s --check-prefixes=NEARDL,NEAR,TINY
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o - %s | FileCheck %s --check-prefixes=NEARDL,NEAR,SMALL
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -emit-llvm -o - %s | FileCheck %s --check-prefixes=NEARDL,NEAR,MEDIUM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -emit-llvm -o - %s | FileCheck %s --check-prefixes=FARDL,FAR,COMPACT
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -emit-llvm -o - %s | FileCheck %s --check-prefixes=FARDL,FAR,LARGE
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -emit-llvm -o - %s | FileCheck %s --check-prefixes=NEARDL,HUGE
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=kernel -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=BAD-KERNEL-MODEL
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=bogus -emit-llvm -o /dev/null %s 2>&1 | FileCheck %s --check-prefix=BAD-BOGUS-MODEL

int *default_pointer;
int (*default_function_pointer)(void);

// NEARDL: target datalayout = "e-m:e-P{{[45]}}-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
// FARDL: target datalayout = "e-m:e-P{{[45]}}-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

// NEAR: @default_pointer = global ptr null, align 2
// FAR: @default_pointer = addrspace(1) global ptr addrspace(1) null, align 2
// HUGE: @default_pointer = addrspace(2) global ptr addrspace(2) null, align 2

// TINY: @default_function_pointer = global ptr addrspace(4) null, align 2
// SMALL: @default_function_pointer = global ptr addrspace(4) null, align 2
// MEDIUM: @default_function_pointer = global ptr addrspace(5) null, align 2
// COMPACT: @default_function_pointer = addrspace(1) global ptr addrspace(4) null, align 2
// LARGE: @default_function_pointer = addrspace(1) global ptr addrspace(5) null, align 2
// HUGE: @default_function_pointer = addrspace(2) global ptr addrspace(5) null, align 2

// TINY: !"ia16-memory-model", !"tiny"
// SMALL: !"ia16-memory-model", !"small"
// MEDIUM: !"ia16-memory-model", !"medium"
// COMPACT: !"ia16-memory-model", !"compact"
// LARGE: !"ia16-memory-model", !"large"
// HUGE: !"ia16-memory-model", !"huge"

// BAD-KERNEL-MODEL: error: unsupported argument 'kernel' to option '-mcmodel=' for target 'ia16-pc-dos-elf'
// BAD-BOGUS-MODEL: error: unsupported argument 'bogus' to option '-mcmodel=' for target 'ia16-pc-dos-elf'
