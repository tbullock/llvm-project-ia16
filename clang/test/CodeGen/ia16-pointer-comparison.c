// REQUIRES: ia16-registered-target
// RUN: %clang -target ia16-pc-dos-elf -mcmodel=small -ffreestanding -S -emit-llvm %s -o - | FileCheck %s --check-prefix=REAL
// RUN: %clang -target ia16-pc-dos-elf -mcmodel=small -mprotected-mode -march=i80286 -ffreestanding -S -emit-llvm %s -o - | FileCheck %s --check-prefix=PROTECTED
// REAL-LABEL: define {{.*}} @far_equal
// REAL: ptrtoint ptr addrspace(1) {{.*}} to i32
// REAL: lshr i32 {{.*}}, 16
// REAL: and i32 {{.*}}, 65535
// REAL: shl i32 {{.*}}, 4
// REAL: add i32
// REAL: icmp eq i32
// PROTECTED-LABEL: define {{.*}} @far_equal
// PROTECTED: icmp eq ptr addrspace(1)
int far_equal(const char __far *a, const char __far *b) { return a == b; }
// REAL-LABEL: define {{.*}} @far_less
// REAL: icmp ult i32
// PROTECTED-LABEL: define {{.*}} @far_less
// PROTECTED: icmp ult ptr addrspace(1)
int far_less(const char __far *a, const char __far *b) { return a < b; }
#ifndef __IA16_PROTECTED_MODE__
// REAL-LABEL: define {{.*}} @huge_equal
// REAL: ptrtoint ptr addrspace(2) {{.*}} to i32
// REAL: icmp eq i32
int huge_equal(const char __huge *a, const char __huge *b) { return a == b; }
#endif
