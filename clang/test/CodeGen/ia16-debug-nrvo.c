// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -debug-info-kind=standalone -O0 -emit-llvm %s -o - | FileCheck %s --check-prefix=RAW
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -debug-info-kind=standalone -O2 -emit-llvm %s -o - | FileCheck %s --check-prefix=OPT
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -debug-info-kind=standalone -O2 -emit-llvm %s -o - | FileCheck %s --check-prefix=OPT
struct result { long a, b, c; };
struct result make_result(int value) {
  struct result r = {value, 2, 3};
  return r;
}
// RAW: #dbg_declare(ptr addrspace(3) %result.ptr, {{.*}}, !DIExpression(DW_OP_deref_size, 2),
// OPT: #dbg_value(ptr addrspace(3) %agg.result, {{.*}}, !DIExpression(DW_OP_deref),
// OPT-NOT: #dbg_declare(ptr undef
