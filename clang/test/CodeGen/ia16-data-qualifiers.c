// RUN: %clang_cc1 -triple ia16-pc-dos-elf -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,NEAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,NEAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,FAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,FAR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,HUGE
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i80286 -target-feature +protected-mode -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,NEAR

// Explicit qualifiers override every memory model's default data pointer.
typedef int __near *near_ptr;
typedef int __far *far_ptr;
typedef int __huge *huge_ptr;
typedef int __seg_ss *ss_ptr;
_Static_assert(sizeof(near_ptr) == 2, "near");
_Static_assert(sizeof(far_ptr) == 4, "far");
_Static_assert(sizeof(huge_ptr) == 4, "huge");
_Static_assert(sizeof(ss_ptr) == 2, "SS");
_Static_assert(_Alignof(near_ptr) == 2 && _Alignof(far_ptr) == 2 &&
               _Alignof(huge_ptr) == 2 && _Alignof(ss_ptr) == 2, "word alignment");
near_ptr n;
far_ptr f;
huge_ptr h;
ss_ptr s;
// CHECK: @n = {{(addrspace\([12]\) )?}}global ptr null, align 2
// CHECK: @f = {{(addrspace\([12]\) )?}}global ptr addrspace(1) null, align 2
// CHECK: @h = {{(addrspace\([12]\) )?}}global ptr addrspace(2) null, align 2
// CHECK: @s = {{(addrspace\([12]\) )?}}global ptr addrspace(3) null, align 2
int *default_ptr;
// NEAR: @default_ptr = global ptr null
// FAR: @default_ptr = addrspace(1) global ptr addrspace(1) null
// HUGE: @default_ptr = addrspace(2) global ptr addrspace(2) null

// Parsing and IR lowering only; no far/huge machine or runtime proof.
int read_near(near_ptr p) { return *p; }
// CHECK-LABEL: define {{.*}}i16 @read_near(ptr noundef
// CHECK: load i16, ptr %{{.*}}, align 2
int read_far(far_ptr p) { return *p; }
// CHECK-LABEL: define {{.*}}i16 @read_far(ptr addrspace(1) noundef
// CHECK: load i16, ptr addrspace(1) %{{.*}}, align 2
int read_huge(huge_ptr p) { return *p; }
// CHECK-LABEL: define {{.*}}i16 @read_huge(ptr addrspace(2) noundef
// CHECK: load i16, ptr addrspace(2) %{{.*}}, align 2
int read_ss(ss_ptr p) { return *p; }
// CHECK-LABEL: define {{.*}}i16 @read_ss(ptr addrspace(3) noundef
// CHECK: load i16, ptr addrspace(3) %{{.*}}, align 2
