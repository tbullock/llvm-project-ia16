// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -O0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=IR,MEDIUM-IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=IR,LARGE-IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O0 -emit-obj -mllvm -verify-machineinstrs -o %t.o %s
// RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=RELOC
// RUN: llvm-objdump -dr --triple=ia16-pc-dos-elf --mcpu=i8086 %t.o | FileCheck %s --check-prefix=ENC

// Far-function-pointer values and indirect calls.
// Linking and execution in distinct code segments remain downstream proof.

typedef int (__far *far_fp)(int);
typedef int (__near *near_fp)(int);

extern int __far far_target(int);
extern int __far far_target_two(int);
extern int __near near_target(int);

far_fp far_initialized = far_target;
far_fp far_table[2] = {far_target, far_target_two};
near_fp near_initialized = near_target;

__attribute__((noinline)) far_fp pass_far(far_fp p) { return p; }
__attribute__((noinline)) far_fp load_far(far_fp *p) { return *p; }

__attribute__((noinline)) int call_far_arg(far_fp p, int x) { return p(x); }

__attribute__((noinline)) int call_far_stack(far_fp p, int x) {
  volatile far_fp saved = p;
  return saved(x);
}

__attribute__((noinline)) int call_far_global(int x) {
  return far_initialized(x);
}

__attribute__((noinline)) int call_far_table(int x) {
  return far_table[1](x);
}

__attribute__((noinline)) near_fp pass_near(near_fp p) { return p; }
__attribute__((noinline)) int call_near_arg(near_fp p, int x) { return p(x); }
__attribute__((noinline)) int call_near_global(int x) {
  return near_initialized(x);
}

// MEDIUM-IR: @far_initialized = global ptr addrspace(5) @far_target, align 2
// MEDIUM-IR: @far_table = global [2 x ptr addrspace(5)] [ptr addrspace(5) @far_target, ptr addrspace(5) @far_target_two], align 2
// MEDIUM-IR: @near_initialized = global ptr addrspace(4) @near_target, align 2
// LARGE-IR: @far_initialized = addrspace(1) global ptr addrspace(5) @far_target, align 2
// LARGE-IR: @far_table = addrspace(1) global [2 x ptr addrspace(5)] [ptr addrspace(5) @far_target, ptr addrspace(5) @far_target_two], align 2
// LARGE-IR: @near_initialized = addrspace(1) global ptr addrspace(4) @near_target, align 2
// IR: define{{.*}} ptr addrspace(5) @pass_far(ptr addrspace(5) noundef %p) addrspace(5)
// IR: ret ptr addrspace(5)
// IR: define{{.*}} ptr addrspace(5) @load_far(
// IR: load ptr addrspace(5)
// IR: ret ptr addrspace(5)
// IR: define{{.*}} i16 @call_far_arg(ptr addrspace(5) noundef %p, i16 noundef %x) addrspace(5)
// IR: call addrspace(5) i16 %
// IR: define{{.*}} i16 @call_far_stack(ptr addrspace(5) noundef %p, i16 noundef %x) addrspace(5)
// IR: store volatile ptr addrspace(5)
// IR: load volatile ptr addrspace(5)
// IR: call addrspace(5) i16 %
// IR: define{{.*}} i16 @call_far_global(i16 noundef %x) addrspace(5)
// IR: load ptr addrspace(5)
// IR: call addrspace(5) i16 %
// IR: define{{.*}} i16 @call_far_table(i16 noundef %x) addrspace(5)
// IR: load ptr addrspace(5)
// IR: call addrspace(5) i16 %
// IR: define{{.*}} ptr addrspace(4) @pass_near(ptr addrspace(4) noundef %p) addrspace(5)
// IR: define{{.*}} i16 @call_near_arg(ptr addrspace(4) noundef %p, i16 noundef %x) addrspace(5)
// IR: call addrspace(4) i16 %

// ASM-LABEL: pass_far:
// ASM: movw 6(%bp), %ax
// ASM-NEXT: movw 8(%bp), %dx
// ASM: lretw
// ASM-LABEL: load_far:
// ASM: movw (%[[BASE:bx|si|di]]), %ax
// ASM-NEXT: movw 2(%[[BASE]]), %dx
// ASM: lretw
// ASM-LABEL: call_far_arg:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM: lcallw *%ss:
// ASM: lretw
// ASM-LABEL: call_far_stack:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM: lcallw *%ss:
// ASM: lretw
// ASM-LABEL: call_far_global:
// ASM: movw far_initialized, %dx
// ASM: lcallw *%ss:
// ASM: lretw
// ASM-LABEL: call_far_table:
// ASM: lcallw *%ss:
// ASM: lretw
// ASM-LABEL: call_near_arg:
// ASM: callw *%
// ASM-NOT: lcallw
// ASM: lretw

// RELOC: Section {{.*}} .rel.data {
// RELOC-NEXT: 0x0 R_386_CODEOFF16 far_target
// RELOC-NEXT: 0x2 R_386_CODESEG16 far_target
// RELOC-NEXT: 0x4 R_386_CODEOFF16 far_target
// RELOC-NEXT: 0x6 R_386_CODESEG16 far_target
// RELOC-NEXT: 0x8 R_386_CODEOFF16 far_target_two
// RELOC-NEXT: 0xA R_386_CODESEG16 far_target_two
// RELOC-NEXT: 0xC R_386_16 near_target
// RELOC-NEXT: 0xC R_386_SUB16 __ia16_code_base
// RELOC-NEXT: }
// RELOC-NOT: R_386_32

// ENC-LABEL: <pass_far>:
// ENC-DAG: movw 0x6(%bp), %ax
// ENC-DAG: movw 0x8(%bp), %cx
// ENC: movw -0x4(%bp), %ax
// ENC-NEXT: movw -0x2(%bp), %dx
// ENC-LABEL: <load_far>:
// ENC: movw ({{%[a-z]+}}), %dx
// ENC: movw ({{%[a-z]+}}), %ax
// ENC-LABEL: <call_far_arg>:
// ENC: lcallw *%ss:
// ENC-LABEL: <call_far_stack>:
// ENC: lcallw *%ss:
// ENC-LABEL: <call_far_global>:
// ENC: lcallw *%ss:
// ENC-LABEL: <call_far_table>:
// ENC: lcallw *%ss:
// ENC-LABEL: <call_near_arg>:
// ENC: callw *%
// ENC-NOT: lcallw
