// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR0
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR2
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -Os -emit-llvm -o - %s | FileCheck %s --check-prefix=IRS
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O0 -S -o - %s | FileCheck %s --check-prefix=ASM0
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O2 -S -o - %s | FileCheck %s --check-prefix=ASM2
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -Os -S -o - %s | FileCheck %s --check-prefix=ASMS
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O0 -mllvm -verify-machineinstrs -emit-obj -o %t.o %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O2 -mllvm -verify-machineinstrs -emit-obj -o %t.o %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -Os -mllvm -verify-machineinstrs -emit-obj -o %t.o %s

// Huge indexing is linear and normalized; far indexing changes only offset.
void __huge *huge_next(void __huge *p) { return (char __huge *)p + 17; }
void __huge *huge_index(void __huge *p, unsigned short i) {
  return (char __huge *)p + i + 17;
}
void __far *far_next(void __far *p) { return (char __far *)p + 17; }

// Far and huge representations can denote the same physical byte.
unsigned char mixed_read(unsigned char __far *p, unsigned char __huge *q) {
  *p = 3;
  *q = 5;
  return *p;
}

// IR0-LABEL: define{{.*}} @huge_next(
// IR0: ptrtoint ptr addrspace(2)
// IR0: inttoptr i32
// IR0-LABEL: define{{.*}} @huge_index(
// IR0: ptrtoint ptr addrspace(2)
// IR2-LABEL: define{{.*}} @huge_next(
// IR2: ptrtoint ptr addrspace(2)
// IR2: inttoptr i32
// IR2-LABEL: define{{.*}} @huge_index(
// IR2: ptrtoint ptr addrspace(2)
// IR2-LABEL: define{{.*}} @mixed_read(
// IR2: store i8 3, ptr addrspace(1)
// IR2: store i8 5, ptr addrspace(2)
// IR2: load i8, ptr addrspace(1)
// IRS-LABEL: define{{.*}} @huge_next(
// IRS: ptrtoint ptr addrspace(2)
// IRS: inttoptr i32
// IRS-LABEL: define{{.*}} @huge_index(
// IRS: ptrtoint ptr addrspace(2)
// IRS-LABEL: define{{.*}} @mixed_read(
// IRS: store i8 3, ptr addrspace(1)
// IRS: store i8 5, ptr addrspace(2)
// IRS: load i8, ptr addrspace(1)
// ASM0-LABEL: huge_next:
// ASM0: andw
// ASM0-LABEL: huge_index:
// ASM0: andw
// ASM2-LABEL: huge_next:
// ASM2: andw
// ASM2-LABEL: huge_index:
// ASM2: andw
// ASM2-LABEL: far_next:
// ASM2-NOT: andw
// ASM2-LABEL: mixed_read:
// ASMS-LABEL: huge_next:
// ASMS: andw
// ASMS-LABEL: huge_index:
// ASMS: andw
// ASMS-LABEL: far_next:
// ASMS-NOT: andw
// ASMS-LABEL: mixed_read:
