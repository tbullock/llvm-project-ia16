// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -emit-llvm -o - %s | FileCheck %s --check-prefix=HUGE

typedef __SIZE_TYPE__ size_type;
_Static_assert(sizeof(size_type) == 4, "size_t is unsigned long32 in all models");
_Static_assert(_Alignof(size_type) == 2, "word-aligned size_t");
_Static_assert((size_type)-1 == 4294967295UL, "full size range");
struct counted { char tag; size_type size; char last; };
_Static_assert(__builtin_offsetof(struct counted, size) == 2, "size member");
_Static_assert(__builtin_offsetof(struct counted, last) == 6, "following member");
_Static_assert(sizeof(struct counted) == 8, "size-containing layout");

// NEAR-LABEL: define{{.*}} i32 @extent(
// NEAR: call addrspace({{[45]}}) { i32, i1 } @llvm.umul.with.overflow.i32(i32 2, i32
// NEAR: ret i32
// FAR-LABEL: define{{.*}} i32 @extent(
// FAR: call addrspace({{[45]}}) { i32, i1 } @llvm.umul.with.overflow.i32(i32 2, i32
// FAR: ret i32
// HUGE-LABEL: define{{.*}} i32 @extent(
// HUGE: call addrspace({{[45]}}) { i32, i1 } @llvm.umul.with.overflow.i32(i32 2, i32
// HUGE: ret i32
size_type extent(size_type n) { return sizeof(int[n]); }

// NEAR-LABEL: define{{.*}} i32 @counted_call(
// NEAR: call{{.*}} i32 @count(i32
// FAR-LABEL: define{{.*}} i32 @counted_call(
// FAR: call{{.*}} i32 @count(i32
// HUGE-LABEL: define{{.*}} i32 @counted_call(
// HUGE: call{{.*}} i32 @count(i32
size_type count(size_type);
size_type counted_call(void) { return count(65536UL); }

// NEAR-LABEL: define{{.*}} void @copy(
// NEAR: call addrspace({{[45]}}) void @llvm.memcpy.p0.p0.i32({{.*}}i32
// FAR-LABEL: define{{.*}} void @copy(
// FAR: call addrspace({{[45]}}) void @llvm.memcpy.p1.p1.i32({{.*}}i32
// HUGE-LABEL: define{{.*}} void @copy(
// HUGE: call addrspace({{[45]}}) void @llvm.memcpy.p2.p2.i32({{.*}}i32
void copy(void *dst, const void *src, size_type n) {
  __builtin_memcpy(dst, src, n);
}
