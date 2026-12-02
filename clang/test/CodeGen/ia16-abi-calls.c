// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=tiny -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=TINY
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O0 -emit-obj -mllvm -verify-machineinstrs -o %t.o0 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -emit-obj -mllvm -verify-machineinstrs -o %t.o2 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -Os -emit-obj -mllvm -verify-machineinstrs -o %t.os %s
#define N __attribute__((noinline))
#define S __attribute__((stdcall,noinline))
#define R __attribute__((regparmcall,noinline))
N int __far far_id(int x) { return x; }
// CHECK-LABEL: far_id:
// CHECK: movw 6(%bp), %ax
// CHECK: lretw
S int std_last(int a,int b) { return b; }
// CHECK-LABEL: std_last:
// CHECK: movw 6(%bp), %ax
// CHECK: retw $4
R int reg_third(int a,int b,int c,int d) { return c; }
// CHECK-LABEL: reg_third:
// CHECK: movw %cx, %ax
// CHECK: retw $2
R long reg_blocked(int a,long b,int c) { return b; }
// CHECK-LABEL: reg_blocked:
// CHECK: movw 4(%bp), %ax
// CHECK: movw 6(%bp), %dx
// CHECK: retw $6
S int __far far_std(int x) { return x; }
// CHECK-LABEL: far_std:
// CHECK: movw 6(%bp), %ax
// CHECK: lretw $2
extern int __far far_external(int);
int direct(int x) { return far_external(x); }
// CHECK-LABEL: direct:
// CHECK: .reloc {{.*}}, R_386_16, far_external
// CHECK-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// CHECK: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// CHECK: addw $2, %sp
// TINY-LABEL: direct:
// TINY: pushw %cs
// TINY-NEXT: callw far_external
// TINY: addw $2, %sp
typedef int (__far *FP)(int);
N int indirect(FP f,int x) { return f(x); }
// CHECK-LABEL: indirect:
// CHECK: lcallw *%ss:
// CHECK: addw $2, %sp
S int __far far_variadic(int marker,...) {
 __builtin_va_list ap; __builtin_va_start(ap,marker);
 return __builtin_va_arg(ap,int);
}
// CHECK-LABEL: far_variadic:
// CHECK: movw 8(%bp), %ax
// CHECK: lretw
struct pair { int a,b; };
R int aggregate_after(int x,struct pair p,int last) { return last; }
// CHECK-LABEL: aggregate_after:
// CHECK: movw 4(%bp), %ax
// CHECK: retw $2
typedef union { int x; unsigned y; } TU __attribute__((transparent_union));
R int transparent(TU x) { return x.x; }
// CHECK-LABEL: transparent:
// CHECK-NOT: (%bp)
// CHECK: retw

extern int consume_far(FP);
int pass_far_address(void) { return consume_far(far_external); }
// CHECK-LABEL: pass_far_address:
// CHECK-DAG: .reloc {{.*}}, R_386_CODESEG16, far_external
// CHECK-DAG: .reloc {{.*}}, R_386_CODEOFF16, far_external
// TINY-LABEL: pass_far_address:
// TINY: movw %cs,
// TINY: callw consume_far
typedef int (*NP)(int);
extern int near_external(int);
extern int consume_near(NP);
int pass_near_address(void) { return consume_near(near_external); }
// CHECK-LABEL: pass_near_address:
// CHECK: .reloc {{.*}}, R_386_16, near_external
// CHECK-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base

R signed char byte_sum(signed char a,signed char b,signed char c) {
 return a+b+c;
}

N signed char cdecl_byte_sum(signed char a,signed char b) { return a+b; }
