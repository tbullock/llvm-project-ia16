// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -S -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -Os -S -o - %s | FileCheck %s
// Explicit near functions isolate scalar value transport from ABI002 far calls.
typedef int __far *farptr;
typedef int __huge *hugeptr;
typedef int __seg_ss *ssptr;
typedef int (__near *nearfn)(void);
typedef int (__far *farfn)(void);
#define ID(T,N) T id_##N(T x) __near { return x; }
ID(signed char,sc)
ID(unsigned char,uc)
ID(_Bool,b)
ID(short,s)
ID(unsigned,u)
ID(long,l)
ID(long long,ll)
ID(float,f)
ID(double,d)
ID(long double,ld)
ID(int *,p)
ID(farptr,fp)
ID(hugeptr,hp)
ID(ssptr,sp)
ID(nearfn,nf)
ID(farfn,ff)

long mixed(signed char a, unsigned char b, long c, farptr d, float e,
           unsigned f) __near { return c; }
unsigned mixed_last(signed char a, unsigned char b, long c, farptr d, float e,
                    unsigned f) __near { return f; }
extern long sink(signed char, unsigned char, long, farptr, float, unsigned) __near;
long call_mixed(void) __near {
  return sink(-2, 255, 0x12345678L, (farptr)0x2468abcdUL, 1.0f, 0x1357);
}
extern farptr pointer_result(void) __near;
unsigned result_segment(void) __near {
  return __builtin_ia16_FP_SEG(pointer_result());
}
unsigned result_offset(void) __near {
  return __builtin_ia16_FP_OFF(pointer_result());
}

// CHECK-LABEL: id_s:
// CHECK: movw 4(%bp), %ax
// CHECK: retw
// CHECK-LABEL: id_u:
// CHECK: movw 4(%bp), %ax
// CHECK: retw
// CHECK-LABEL: id_l:
// CHECK: movw 4(%bp), %ax
// CHECK: movw 6(%bp), %dx
// CHECK: retw
// CHECK-LABEL: id_f:
// CHECK: movw 4(%bp), %ax
// CHECK: movw 6(%bp), %dx
// CHECK: retw
// CHECK-LABEL: id_p:
// CHECK: movw 4(%bp), %ax
// CHECK: retw
// CHECK-LABEL: id_fp:
// CHECK: movw 4(%bp), %ax
// CHECK: movw 6(%bp), %dx
// CHECK: retw
// CHECK-LABEL: id_hp:
// CHECK: movw 4(%bp), %ax
// CHECK: movw 6(%bp), %dx
// CHECK: retw
// CHECK-LABEL: id_sp:
// CHECK: movw 4(%bp), %ax
// CHECK: retw
// CHECK-LABEL: id_nf:
// CHECK: movw 4(%bp), %ax
// CHECK: retw
// CHECK-LABEL: id_ff:
// CHECK: movw 4(%bp), %ax
// CHECK: movw 6(%bp), %dx
// CHECK: retw
// CHECK-LABEL: mixed:
// CHECK: movw 8(%bp), %ax
// CHECK: movw 10(%bp), %dx
// CHECK: retw
// CHECK-LABEL: mixed_last:
// CHECK: movw 20(%bp), %ax
// CHECK: retw
// CHECK-LABEL: call_mixed:
// CHECK: callw sink
// CHECK: addw $18, %sp
// CHECK: retw
// CHECK-LABEL: result_segment:
// CHECK: callw pointer_result
// CHECK: movw %dx, %ax
// CHECK: retw
// CHECK-LABEL: result_offset:
// CHECK: callw pointer_result
// CHECK-NOT: movw %dx, %ax
// CHECK: retw
