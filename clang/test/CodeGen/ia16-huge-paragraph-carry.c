// Normalize huge pointers in paragraph units without changing their encoding.
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o - %s | FileCheck %s
// The semantic constant and runtime controls accompany these lowering checks.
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
// CHECK: inttoptr i32 {{.*}} to ptr addrspace(2)
char __huge *construct(unsigned long bits) { return (char __huge *)bits; }
// CHECK-LABEL: define{{.*}} @advance(
// CHECK: add i32
// CHECK: add i16
// CHECK: inttoptr i32 {{.*}} to ptr addrspace(2)
char __huge *advance(char __huge *p, long delta) { return p + delta; }
// CHECK-LABEL: define{{.*}} @far_construct(
// CHECK-NOT: lshr
// CHECK: inttoptr i32 {{.*}} to ptr addrspace(1)
char __far *far_construct(unsigned long bits) { return (char __far *)bits; }

// Each conversion must bind to i32 with the original source signedness BEFORE
// normalization. This includes scalar conversion and explicit cast paths.
// CHECK-LABEL: define{{.*}} @signed_byte(
// CHECK: sext i8 {{.*}} to i32
// CHECK: and i32 {{.*}}, 65535
char __huge *signed_byte(signed char v) { return (char __huge *)v; }
// CHECK-LABEL: define{{.*}} @unsigned_byte(
// CHECK: zext i8 {{.*}} to i32
// CHECK: and i32 {{.*}}, 65535
char __huge *unsigned_byte(unsigned char v) { return (char __huge *)v; }
// CHECK-LABEL: define{{.*}} @signed_word(
// CHECK: sext i16 {{.*}} to i32
// CHECK: and i32 {{.*}}, 65535
char __huge *signed_word(short v) { return (char __huge *)v; }
// CHECK-LABEL: define{{.*}} @unsigned_word(
// CHECK: zext i16 {{.*}} to i32
// CHECK: and i32 {{.*}}, 65535
char __huge *unsigned_word(unsigned short v) { return (char __huge *)v; }
// CHECK-LABEL: define{{.*}} @signed_wide(
// CHECK: trunc i64 {{.*}} to i32
// CHECK: and i32 {{.*}}, 65535
char __huge *signed_wide(long long v) { return (char __huge *)v; }
// CHECK-LABEL: define{{.*}} @unsigned_wide(
// CHECK: trunc i64 {{.*}} to i32
// CHECK: and i32 {{.*}}, 65535
char __huge *unsigned_wide(unsigned long long v) { return (char __huge *)v; }
// CHECK-LABEL: define{{.*}} @boolean(
// CHECK: zext i1 {{.*}} to i32
// CHECK: and i32 {{.*}}, 65535
char __huge *boolean(_Bool v) { return (char __huge *)v; }

// Observe constant encodings independently of the IR lowering sequence.
// CHECK-LABEL: define{{.*}} @observed_negative_constant(
// CHECK: ret i32 268304399
unsigned long observed_negative_constant(void) { return (unsigned long)(char __huge *)(signed char)-1; }
// CHECK-LABEL: define{{.*}} @observed_wide_constant(
// CHECK: ret i32 396034056
unsigned long observed_wide_constant(void) { return (unsigned long)(char __huge *)0x112345678ULL; }
// CHECK-LABEL: define{{.*}} @observed_bool_constant(
// CHECK: ret i32 1
unsigned long observed_bool_constant(void) { return (unsigned long)(char __huge *)((_Bool)1); }
