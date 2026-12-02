// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -S -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -O0 -mllvm -verify-machineinstrs -emit-obj -o %t %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=huge -O0 -mllvm -verify-machineinstrs -emit-obj -o %t %s
void __far *from_ds(void __near *p) { return (void __far *)p; }
void __far *from_ss(void __seg_ss *p) { return (void __far *)p; }
typedef int (*NearCode)(void) __near;
typedef int (*FarCode)(void) __far;
FarCode from_cs(NearCode p) { return (FarCode)p; }
void __near *to_near(void __far *p) { return (void __near *)p; }
void __seg_ss *to_ss(void __far *p) { return (void __seg_ss *)p; }
NearCode to_code(FarCode p) { return (NearCode)p; }
void __huge *to_huge(void __far *p) { return (void __huge *)p; }
void __huge *ds_huge(void __near *p) { return (void __huge *)p; }
void __huge *ss_huge(void __seg_ss *p) { return (void __huge *)p; }
void __far *from_huge(void __huge *p) { return (void __far *)p; }
void __far *null_ds(void) { return (void __far *)(void __near *)0; }
void __far *null_ss(void) { return (void __far *)(void __seg_ss *)0; }
FarCode null_cs(void) { return (FarCode)(NearCode)0; }
// A model-default stack spill must not require a far memory access.
int local_spill(int x) __near { return x; }
extern void escape(void __far *);
void stack_address(int x) __near { escape((void __far *)&x); }
// CHECK-LABEL: from_ds:
// CHECK: movw %ds,
// CHECK: je
// CHECK-LABEL: from_ss:
// CHECK: movw %ss,
// CHECK: je
// CHECK-LABEL: from_cs:
// CHECK: movw %cs,
// CHECK: je
// CHECK-LABEL: to_near:
// CHECK: movw 4(%bp), %ax
// CHECK-LABEL: to_ss:
// CHECK: movw 4(%bp), %ax
// CHECK-LABEL: to_code:
// CHECK: movw 4(%bp), %ax
// CHECK-LABEL: to_huge:
// CHECK: andw
// CHECK: shrw
// CHECK: addw
// CHECK-LABEL: ds_huge:
// CHECK: movw %ds,
// CHECK-LABEL: ss_huge:
// CHECK: movw %ss,
// CHECK-LABEL: from_huge:
// CHECK: movw 4(%bp), %ax
// CHECK: movw 6(%bp), %dx
// CHECK-LABEL: null_ds:
// CHECK: movw $0, %ax
// CHECK: movw $0, %dx
// CHECK-LABEL: null_ss:
// CHECK: movw $0, %ax
// CHECK: movw $0, %dx
// CHECK-LABEL: null_cs:
// CHECK: movw $0, %ax
// CHECK: movw $0, %dx
// CHECK-LABEL: stack_address:
// CHECK: movw %ss,
