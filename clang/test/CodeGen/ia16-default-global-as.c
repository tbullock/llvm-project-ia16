// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -emit-llvm -O0 -o - %s | FileCheck %s --check-prefixes=FAR,COMPACT
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -emit-llvm -O2 -o - %s | FileCheck %s --check-prefixes=FAR,LARGE,TABLE
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -emit-llvm -Os -o - %s | FileCheck %s --check-prefixes=FAR,COMPACT,TABLE
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -emit-llvm -O0 -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -emit-llvm -O0 -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -emit-llvm -O0 -o - %s | FileCheck %s --check-prefix=HUGE
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -target-abi large -emit-llvm -o /dev/null %s 2>&1 | FileCheck %s --check-prefix=BAD
// RUN: %clang -ffreestanding -target ia16-pc-dos-elf -mcmodel=compact -emit-llvm -c -O2 %s -o %t.bc
// RUN: %clang -ffreestanding -target ia16-pc-dos-elf -x ir -c %t.bc -o %t.o
// RUN: not %clang -ffreestanding -target ia16-pc-dos-elf -mcmodel=large -x ir -c %t.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=CONFLICT
// FAR: target datalayout = "e-m:e-P{{[45]}}-G1-p:16:16-{{.*}}-S16-A3"
// FAR: @ordinary = {{.*}}addrspace(1) global i16 7
// TABLE: @switch.table.{{.*}} = {{.*}}addrspace(1) constant
// TABLE: getelementptr {{.*}}ptr addrspace(1) @switch.table.
// COMPACT: !{{[0-9]+}} = !{i32 1, !"target-abi", !"compact"}
// LARGE: !{{[0-9]+}} = !{i32 1, !"target-abi", !"large"}
// NEAR: target datalayout = "e-m:e-P{{[45]}}-p:16:16-{{.*}}-S16-A3"
// NEAR: @ordinary = {{.*}}global i16 7
// HUGE: target datalayout = "e-m:e-P{{[45]}}-p:16:16-{{.*}}-S16-A3"
// HUGE: @ordinary = {{.*}}addrspace(2) global i16 7
// BAD: error:
// CONFLICT: IA-16 target-abi option differs from module flag
int ordinary = 7;
int generated_signal_index(int n) {
  switch (n) {
  case 6: return 0;
  case 8: return 1;
  case 4: return 2;
  case 2: return 3;
  case 11: return 4;
  case 15: return 5;
  default: return -1;
  }
}
