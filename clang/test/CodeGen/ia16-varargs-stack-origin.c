// RUN: %clang_cc1 -triple ia16-unknown-none-elf -emit-llvm -o - %s | FileCheck %s
// A runtime count prevents folding the cursor directly into a BP-relative
// argument. Every indirect unnamed-argument load must retain SS provenance.
__attribute__((no_assume_ds_data, restore_ds))
long sum(unsigned count, ...) {
  __builtin_va_list ap;
  __builtin_va_start(ap, count);
  long result = 0;
  while (count--) result += __builtin_va_arg(ap, long);
  __builtin_va_end(ap);
  return result;
}
// CHECK-LABEL: define{{.*}} @sum(
// CHECK: [[OFFSET:%.*]] = ptrtoint ptr {{%.*}} to i16
// CHECK: [[STACK:%.*]] = inttoptr i16 [[OFFSET]] to ptr addrspace(3)
// CHECK: load i32, ptr addrspace(3) [[STACK]], align 2
