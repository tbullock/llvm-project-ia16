// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -emit-llvm -o - %s | FileCheck %s --check-prefix=IA16
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -emit-llvm -o - %s | FileCheck %s --check-prefix=IA16
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -emit-llvm -o - %s | FileCheck %s --check-prefix=IA16
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -emit-llvm -o - %s | FileCheck %s --check-prefix=IA16
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -emit-llvm -o - %s | FileCheck %s --check-prefix=IA16
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -emit-llvm -o - %s | FileCheck %s --check-prefix=IA16
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=OPT
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -Os -emit-llvm -o - %s | FileCheck %s --check-prefix=OPT
// RUN: %clang_cc1 -triple i386-unknown-linux -emit-llvm -o - %s | FileCheck %s --check-prefix=X86
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -ftrivial-auto-var-init=zero -emit-llvm -o - %s | FileCheck %s --check-prefix=INIT
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -ftrivial-auto-var-init=pattern -emit-llvm -o - %s | FileCheck %s --check-prefix=INIT
void sink(void *);
// IA16-LABEL: define{{.*}} void @dimensions(
// IA16: call addrspace({{[45]}}) { i32, i1 } @llvm.umul.with.overflow.i32
// IA16: extractvalue { i32, i1 } {{.*}}, 1
// IA16: select i1 {{.*}}, i32 -1, i32
// IA16: alloca i16, i32{{.*}}, addrspace(3)
// X86-LABEL: define{{.*}} void @dimensions(
// X86-NOT: llvm.umul.with.overflow
// X86: mul nuw i32
// INIT-LABEL: define{{.*}} void @dimensions(
// INIT: call addrspace({{[45]}}) { i32, i1 } @llvm.umul.with.overflow.i32
// INIT: alloca i16, i32{{.*}}, addrspace(3)
// INIT: call addrspace({{[45]}}) { i32, i1 } @llvm.umul.with.overflow.i32
void dimensions(unsigned long n, unsigned long m) {
  int a[n][m];
  sink(a);
}
// IA16-LABEL: define{{.*}} void @wide_bound(
// IA16: icmp ugt i64 {{.*}}, 4294967295
// IA16: trunc i64 {{.*}} to i32
// IA16: select i1 {{.*}}, i32 -1, i32
// IA16: alloca i8, i32 {{.*}}, addrspace(3)
void wide_bound(unsigned long long n) {
  char a[n];
  sink(a);
}
// IA16-LABEL: define{{.*}} i32 @sizeof_only(
// IA16-NOT: @llvm.stacksave
// IA16-NOT: @__ia16_check_stack_extent
// IA16: call addrspace({{[45]}}) { i32, i1 } @llvm.umul.with.overflow.i32(i32 2, i32
// IA16-NOT: @llvm.stacksave
// IA16-NOT: @__ia16_check_stack_extent
// IA16: ret i32
unsigned long sizeof_only(unsigned long n) { return sizeof(int[n]); }
// IA16-LABEL: define{{.*}} void @constant_dimension(
// IA16: alloca [3 x i16], i32{{.*}}, addrspace(3)
void constant_dimension(unsigned long n) {
  int a[n][3];
  sink(a);
}
// IA16-LABEL: define{{.*}} void @builtin_allocation(
// IA16: alloca i8, i32 {{.*}}, addrspace(3)
void builtin_allocation(unsigned long n) { sink(__builtin_alloca(n)); }
// IA16-LABEL: define{{.*}} void @builtin_variants(
// IA16: alloca i8, i32 {{.*}}, align 16, addrspace(3)
// IA16: alloca i8, i32 {{.*}}, align 16, addrspace(3)
// IA16: alloca i8, i32 {{.*}}, addrspace(3)
void builtin_variants(unsigned long n) {
  sink(__builtin_alloca_with_align(n, 128));
  sink(__builtin_alloca_with_align_uninitialized(n, 128));
  sink(__builtin_alloca_uninitialized(n));
}

// OPT-LABEL: define{{.*}} i32 @only_size_optimized(
// OPT-NOT: __ia16_check_stack_extent
// OPT-NOT: llvm.stacksave
// OPT: ret i32
unsigned long only_size_optimized(unsigned long n) { return sizeof(int[n]); }
// OPT-LABEL: define{{.*}} i32 @ordinary_multiply(
// OPT: mul i32
// OPT-NOT: llvm.umul.with.overflow
// OPT: ret i32
unsigned long ordinary_multiply(unsigned long n, unsigned long m) { return n*m; }

// OPT-LABEL: define{{.*}} i32 @wide_constant_size(
// OPT: ret i32 -1
unsigned long wide_constant_size(void) {
  unsigned long long n = 0x100000001ULL;
  return sizeof(char[n]);
}
// OPT-LABEL: define{{.*}} i32 @overflow_constant_size(
// OPT: ret i32 -1
unsigned long overflow_constant_size(void) {
  unsigned long n = 65536, m = 65536;
  return sizeof(char[n][m]);
}
// OPT-LABEL: define{{.*}} i32 @sticky_zero_size(
// OPT: ret i32 -1
unsigned long sticky_zero_size(void) {
  unsigned long long n = 0x100000001ULL;
  unsigned long m = 0;
  return sizeof(char[n][m]);
}
// OPT-LABEL: define{{.*}} i32 @representable_large_size(
// OPT: ret i32 80000
unsigned long representable_large_size(void) {
  unsigned long n = 40000;
  return sizeof(int[n]);
}
