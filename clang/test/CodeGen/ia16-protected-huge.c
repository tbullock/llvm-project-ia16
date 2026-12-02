// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -emit-llvm -O2 -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -emit-obj -O0 -o %t.o %s
// RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=REL
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -emit-obj -O2 -o %t.o %s
// RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=REL
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -emit-obj -Os -o %t.o %s
// RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=REL
// IR: target datalayout = "e-m:e-P5-G2-{{.*}}a:0:16-n8:16-S16-A3"
// IR-DAG: !{i32 1, !"target-abi", !"huge-pm"}
// IR-DAG: !{i32 1, !"ia16-abi-version", i32 1536}
// REL-DAG: R_386_PHUGE_ABI
// REL-DAG: R_386_PHUGE32 arena
// REL-DAG: R_386_PHUGE32 near_array
// REL-DAG: R_386_PFAR32 word
// REL-DAG: R_386_PLINEARHI16
char arena[131104];
char __near near_array[8];
int word;
char *inside = arena + 65535L;
char *ending = arena + sizeof(arena);
char *near_inside = (char *)(near_array + 5);
int __far *far_word = (int __far *)&word;
char *from_far_constant = (char *)(char __far *)0x00408000UL;
char __far *to_far_constant = (char __far *)(char *)0x48000UL;
char *near_constant = (char *)(char __near *)0xfe00;
char *add(char *p, long n) { return p+n; }
long distance(char *a, char *b) { return a-b; }
char load(char *p) { return *p; }
int read_word(void) { return word; }
char *widen_near(char __near *p) { return (char *)p; }
char *widen_far(char __far *p) { return (char *)p; }
char __far *narrow_far(char *p) { return (char __far *)p; }
unsigned int canonical_selector(char *p) { return __builtin_ia16_FP_SEG(p); }

// Incomplete external declarations preserve the relative initializer offset.
extern char __near external_near[];
char *external_inside = (char *)(external_near + 5);
char *external_outer = (char *)(external_near + 5) + 1;
// REL-DAG: R_386_PHUGE32 external_near
