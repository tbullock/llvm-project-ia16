// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -O0 -S -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -O2 -S -o - %s | FileCheck %s --check-prefix=OPT
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -O0 -emit-obj -o %t.o %s
// RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=RELOC
// RUN: llvm-readobj --hex-dump=.data %t.o | FileCheck %s --check-prefix=DATA

typedef unsigned char u8;

volatile u8 __far far_alpha[16] __attribute__((section(".far.alpha")));
volatile u8 __far far_beta[16] __attribute__((section(".far.beta")));
volatile u8 __far *initialized_alpha = far_alpha;
volatile u8 __far *initialized_beta = far_beta + 3;

u8 read_alpha(unsigned index) { return far_alpha[index]; }
u8 read_beta(unsigned index) { return far_beta[index]; }
u8 read_beta_fixed(void) { return far_beta[3]; }

// DATA: 00000000 03000000

// OPT-LABEL: read_alpha:
// OPT-NOT: sarw
// OPT: .reloc {{.*}}, R_386_SEG16, far_alpha
// OPT-LABEL: read_beta:
// OPT-NOT: sarw
// OPT: .reloc {{.*}}, R_386_SEG16, far_beta

// ASM-DAG: .reloc {{.*}}, R_386_HUGE8, far_alpha
// ASM-DAG: .reloc {{.*}}, R_386_SEG16, far_alpha
// ASM-DAG: .reloc {{.*}}, R_386_HUGE8, far_beta
// ASM-DAG: .reloc {{.*}}, R_386_SEG16, far_beta
// ASM-NOT: R_386_SUB16, __ia16_data_base

// RELOC: Section {{.*}} .rel.text {
// RELOC-DAG: R_386_HUGE8 far_alpha
// RELOC-DAG: R_386_SEG16 far_alpha
// RELOC-DAG: R_386_HUGE8 far_beta
// RELOC-DAG: R_386_SEG16 far_beta
// RELOC: Section {{.*}} .rel.data {
// RELOC-NEXT: {{.*}} R_386_FAR32 far_alpha
// RELOC-NEXT: {{.*}} R_386_FAR32 far_beta
// RELOC-NOT: R_386_SUB16 __ia16_data_base
