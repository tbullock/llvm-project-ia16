// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -fwrapv-pointer -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -fdefined-pointer-subtraction -emit-llvm -o - %s | FileCheck %s --check-prefix=STABLE
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -emit-llvm -o - %s | FileCheck %s --check-prefix=HUGE
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -emit-llvm -o - %s | FileCheck %s --check-prefix=X64

typedef __PTRDIFF_TYPE__ ptrdiff_t;
void consume(ptrdiff_t);

// NEAR-LABEL: define{{.*}} i16 @bytes(
// NEAR: ret i16
// FAR-LABEL: define{{.*}} i16 @bytes(
// FAR: sub i32
// FAR: trunc i32 {{.*}} to i16
// FAR: ret i16
// HUGE-LABEL: define{{.*}} i32 @bytes(
// HUGE: ret i32
// X64-LABEL: define{{.*}} i64 @bytes(
// X64: ret i64
ptrdiff_t bytes(const char *end, const char *begin) { return end - begin; }

// FAR-LABEL: define{{.*}} i16 @words(
// FAR: sdiv exact i32 {{.*}}, 2
// FAR: trunc i32 {{.*}} to i16
// FAR: ret i16
ptrdiff_t words(const int *end, const int *begin) { return end - begin; }

// FAR-LABEL: define{{.*}} void @passed(
// FAR: trunc i32 {{.*}} to i16
// FAR: call addrspace({{[45]}}) void @consume(i16
void passed(const char *end, const char *begin) { consume(end - begin); }

// FAR-LABEL: define{{.*}} i16 @rows(
// FAR: sdiv exact i32
// FAR: trunc i32 {{.*}} to i16
// FAR: ret i16
ptrdiff_t rows(int width, const int (*end)[width], const int (*begin)[width]) {
  return end - begin;
}

#ifdef __IA16__
// Explicit segmented pointers use physical, wide subtraction even in a
// near-data model. The element division precedes the public result narrowing.
// NEAR-LABEL: define{{.*}} i16 @far_words(
// NEAR: ptrtoint ptr addrspace(1) {{.*}} to i32
// NEAR: lshr i32 {{.*}}, 16
// NEAR: shl i32 {{.*}}, 4
// NEAR: and i32 {{.*}}, 65535
// NEAR: sub i32
// NEAR: sdiv exact i32 {{.*}}, 2
// NEAR: trunc i32 {{.*}} to i16
ptrdiff_t far_words(const int __far *end, const int __far *begin) {
  return end - begin;
}

// NEAR-LABEL: define{{.*}} i16 @huge_words(
// NEAR: ptrtoint ptr addrspace(2) {{.*}} to i32
// NEAR: sub i32
// NEAR: sdiv exact i32 {{.*}}, 2
// NEAR: trunc i32 {{.*}} to i16
ptrdiff_t huge_words(const int __huge *end, const int __huge *begin) {
  return end - begin;
}

#endif

// STABLE-LABEL: define{{.*}} i16 @words(
// STABLE: sdiv i32 {{.*}}, 2
// STABLE: trunc i32 {{.*}} to i16
// STABLE: ret i16
// STABLE-LABEL: define{{.*}} i16 @rows(
// STABLE: sdiv i32
// STABLE: trunc i32 {{.*}} to i16
// STABLE: ret i16
