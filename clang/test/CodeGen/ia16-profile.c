// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=small -mreal-mode -O2 -fprofile-instr-generate -fprofile-update=single -S -emit-llvm %s -o - | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=medium -mreal-mode -O2 -fprofile-instr-generate -S -emit-llvm %s -o - | FileCheck %s
// RUN: %clang --target=i386-unknown-linux -ffreestanding -O2 -fprofile-instr-generate -S -emit-llvm %s -o - | FileCheck %s --check-prefix=X86
// RUN: %clang --target=x86_64-unknown-linux -ffreestanding -O2 -fprofile-instr-generate -S -emit-llvm %s -o - | FileCheck %s --check-prefix=X86
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-generate -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -fcs-profile-generate -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -fprofile-instr-generate -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODEL
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=small -march=i80286 -mprotected-mode -fprofile-instr-generate -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODEL
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-instr-generate -fprofile-update=atomic -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=ATOMIC
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-instr-generate -fprofile-update=prefer-atomic -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=ATOMIC
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-instr-generate=counts.profraw -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPORT
// RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-instr-generate -fprofile-continuous -S -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPORT
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-instr-generate -fno-profile-instr-generate -mcmodel=large -S -emit-llvm %s -o - | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-generate -fno-profile-generate -S -emit-llvm %s -o - | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -fprofile-instr-generate=unused -fprofile-instr-generate -fprofile-update=atomic -fprofile-update=single -S -emit-llvm %s -o - | FileCheck %s
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -fcs-profile-generate -fno-profile-generate -S -emit-llvm %s -o - | FileCheck %s --check-prefix=NONE
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -ffreestanding -fprofile-instrument=llvm -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=CC1
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -ffreestanding -fprofile-instrument=clang -fprofile-update=atomic -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=CC1
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -ffreestanding -fprofile-instrument=clang -fprofile-instrument-path=x.profraw -emit-llvm %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=CC1
// CC1: IA-16 profiling supports single frontend counters without file export only
// CHECK: @__profc_work = private global [2 x i64] zeroinitializer, section "__llvm_prf_cnts", comdat, align 8
// CHECK: @__profd_work = private global { i64, i64, i16, i16, i16, ptr, ptr, i32, [3 x i16], i16, i32 }
// CHECK: load i64
// CHECK: add i64
// CHECK: store i64
// X86: @__profc_work = private global [2 x i64] zeroinitializer, section "__llvm_prf_cnts", comdat, align 8
// MODE: IA-16 profiling requires -fprofile-instr-generate
// MODEL: IA-16 profiling requires real-mode small/medium and software FP
// ATOMIC: IA-16 profiling requires -fprofile-update=single
// EXPORT: IA-16 profiling supports explicit counters only
// NONE-NOT: __profc_
// NONE: define
unsigned int work(unsigned int n) { return n ? 3 : 1; }
