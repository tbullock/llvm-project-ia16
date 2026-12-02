// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -O0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -O2 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -Os -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -O2 -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,FAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=IPO
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -Os -emit-llvm -o - %s | FileCheck %s --check-prefix=IPO
// RUN: %clang_cc1 -triple x86_64-unknown-none-elf -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=X86
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -O1 -disable-llvm-passes -emit-llvm-bc -o %t.bc %s
// RUN: llvm-lto -exported-symbol=ipo_vla -exported-symbol=ipo_alloca %t.bc -o %t.full.o
// RUN: llvm-objdump -dr --triple=ia16 --disassemble-symbols=ipo_vla,ipo_alloca %t.full.o | FileCheck %s --check-prefix=LTO
// RUN: opt -module-summary %t.bc -o %t.thin.bc
// RUN: llvm-lto -thinlto-action=run %t.thin.bc
// RUN: llvm-objdump -dr --triple=ia16 --disassemble-symbols=ipo_vla,ipo_alloca %t.thin.bc.thinlto.o | FileCheck %s --check-prefix=LTO


// CHECK-LABEL: define{{.*}} @vla(
// CHECK: icmp ugt {{i32|i64}} {{.*}}, {{16383|32767}}
// CHECK: call addrspace({{4|5}}) void @__ia16_check_stack_extent(
// CHECK: unreachable
// CHECK: alloca i16,
void use(void *);
void vla(unsigned long n) { short a[n]; use(a); }
// NEAR: declare void @__ia16_check_stack_extent(i64, i64, i16, i16){{.*}}addrspace(4)
// FAR: declare void @__ia16_check_stack_extent(i64, i64, i16, i16){{.*}}addrspace(5)
// CHECK-LABEL: define{{.*}} @plain(
// CHECK: call addrspace({{4|5}}) void @__ia16_check_stack_extent(
// CHECK: unreachable
void plain(unsigned long n) { use(__builtin_alloca(n)); }
// CHECK-LABEL: define{{.*}} @aligned(
// CHECK: call addrspace({{4|5}}) void @__ia16_check_stack_extent(
// CHECK: unreachable
void aligned(unsigned long n) { use(__builtin_alloca_with_align(n, 128)); }
// CHECK-LABEL: define{{.*}} @query(
// CHECK-NOT: __ia16_check_stack_extent
// CHECK: ret
unsigned long query(unsigned long n) { return sizeof(short[n]); }
// X86-NOT: __ia16_check_stack_extent

static int original_vla(unsigned long n) { volatile char a[n]; a[n-1]=42; return a[n-1]; }
static int original_alloca(unsigned long n) { volatile char *a=__builtin_alloca(n); a[n-1]=42; return a[n-1]; }
int ipo_vla(void) { return original_vla(32768UL); }
int ipo_alloca(void) { return original_alloca(32768UL); }

// IPO-LABEL: define{{.*}} @ipo_vla(
// IPO: call addrspace(4) void @__ia16_check_stack_extent(i64 32768, i64 1,
// IPO-NEXT: unreachable
// IPO-LABEL: define{{.*}} @ipo_alloca(
// IPO: call addrspace(4) void @__ia16_check_stack_extent(i64 32768, i64 1,
// IPO-NEXT: unreachable
// LTO-LABEL: <ipo_vla>:
// LTO: movw $0x8000,
// LTO: callw
// LTO-NEXT: {{.*}}R_386_PC16 __ia16_check_stack_extent
// LTO-NOT: retw
// LTO-LABEL: <ipo_alloca>:
// LTO: movw $0x8000,
// LTO: callw
// LTO-NEXT: {{.*}}R_386_PC16 __ia16_check_stack_extent
// LTO-NOT: retw
