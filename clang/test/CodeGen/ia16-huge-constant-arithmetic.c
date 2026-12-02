// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -O2 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -Os -emit-llvm -o - %s | FileCheck %s
// Absolute encodings must normalize before integer observation/static emission.
typedef unsigned long u32;
// CHECK: @positive = {{.*}}constant i32 305594368
const u32 positive = (u32)((char __huge *)0x12340020UL + 16);
// CHECK: @negative = {{.*}}constant i32 305463311
const u32 negative = (u32)((char __huge *)0x12340020UL - 1);
// CHECK: @positive_pointer = {{.*}}global ptr addrspace(2) inttoptr (i32 305594368 to ptr addrspace(2))
char __huge *positive_pointer = (char __huge *)0x12340020UL + 16;
// CHECK: @negative_pointer = {{.*}}global ptr addrspace(2) inttoptr (i32 305463311 to ptr addrspace(2))
char __huge *negative_pointer = (char __huge *)0x12340020UL - 1;
// CHECK: @converted = {{.*}}constant i32 305528832
const u32 converted = (u32)(char __huge *)(char __far *)0x12340020UL;
// CHECK: @scaled = {{.*}}constant i32 305594368
const u32 scaled = (u32)((unsigned long __huge *)0x12340020UL + 4);
struct HugeStruct { char first[32768], second[32768]; char member; };
// CHECK: @member_bits = {{.*}}constant i32 573964288
const u32 member_bits = (u32)&((struct HugeStruct __huge *)0x12340020UL)->member;
// CHECK: @member_pointer = {{.*}}global ptr addrspace(2) inttoptr (i32 573964288 to ptr addrspace(2))
char __huge *member_pointer = &((struct HugeStruct __huge *)0x12340020UL)->member;
// These absolute comparison/difference controls expose AST/runtime agreement;
// symbolic same-array tests below retain C object-relative semantics.
// CHECK: @equal = {{.*}}constant i16 1
const int equal = ((char __huge *)0x12340020UL - 1) == (char __huge *)0x1235000fUL;
// CHECK: @difference = {{.*}}constant i32 16
const long difference = (char __huge *)0x12370000UL - (char __huge *)0x12360000UL;
// CHECK: @far_alias = {{.*}}constant i16 1
const int far_alias = (char __far *)0x12340020UL == (char __far *)0x12360000UL;
// CHECK: @far_order = {{.*}}constant i16 1
const int far_order = (char __far *)0x12350020UL > (char __far *)0x12360000UL;
// CHECK: @far_difference = {{.*}}constant i32 16
const long far_difference = (char __far *)0x12370000UL - (char __far *)0x12360000UL;
char __huge array[80];
// CHECK: @symbolic_difference = {{.*}}constant i32 16
const long symbolic_difference = (array + 48) - (array + 32);
// CHECK: @symbolic_equal = {{.*}}constant i16 1
const int symbolic_equal = (array + 32 - 1) == (array + 31);
// CHECK-LABEL: define{{.*}} @negative_bits(
// CHECK: ret i32 305463311
u32 negative_bits(void) { return (u32)((char __huge *)0x12340020UL - 1); }
// CHECK-LABEL: define{{.*}} @positive_bits(
// CHECK: ret i32 305594368
u32 positive_bits(void) { return (u32)((char __huge *)0x12340020UL + 16); }
