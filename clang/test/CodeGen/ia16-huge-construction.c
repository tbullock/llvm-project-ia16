// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=OPT
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -Os -emit-llvm -o - %s | FileCheck %s --check-prefix=OPT
// CHECK: @folded = {{.*}}constant i32 305528832
// OPT: @folded = {{.*}}constant i32 305528832
const unsigned long folded = (unsigned long)(char __huge *)0x12340020UL;
// CHECK-LABEL: define{{.*}} @constant_bits(
// CHECK: ret i32 305528832
// OPT-LABEL: define{{.*}} @constant_bits(
// OPT: ret i32 305528832
unsigned long constant_bits(void) {
  return (unsigned long)(char __huge *)0x12340020UL;
}
// CHECK-LABEL: define{{.*}} @construct(
// CHECK: and i32 {{.*}}, 65535
// CHECK: lshr i32 {{.*}}, 16
// CHECK: trunc i32 {{.*}} to i16
// CHECK: lshr i32 {{.*}}, 4
// CHECK: trunc i32 {{.*}} to i16
// CHECK: add i16
// CHECK: zext i16 {{.*}} to i32
// CHECK: shl i32 {{.*}}, 16
// CHECK: and i32 {{.*}}, 15
// CHECK: or i32
// CHECK: inttoptr i32 {{.*}} to ptr addrspace(2)
char __huge *construct(unsigned long bits) { return (char __huge *)bits; }
// CHECK-LABEL: define{{.*}} @far_construct(
// CHECK-NOT: lshr
// CHECK: inttoptr i32 {{.*}} to ptr addrspace(1)
char __far *far_construct(unsigned long bits) { return (char __far *)bits; }
