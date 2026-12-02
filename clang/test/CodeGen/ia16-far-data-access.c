// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=compact -O2 -emit-obj -o %t.o %s
// RUN: llvm-readobj --relocations --symbols %t.o | FileCheck %s --check-prefix=OBJ

typedef unsigned short u16;
typedef volatile u16 __far *far_u16p;

volatile u16 __far far_alpha __attribute__((section(".far.alpha"))) = 0x1357;
volatile u16 __far far_beta __attribute__((section(".far.beta"))) = 0x2468;

far_u16p __near initialized_alpha = &far_alpha;
far_u16p __near initialized_beta = &far_beta;

u16 __near load_far(far_u16p p) { return *p; }
void __near store_far(far_u16p p, u16 value) { *p = value; }

u16 __near load_initialized_alpha(void) { return *initialized_alpha; }
u16 __near load_initialized_beta(void) { return *initialized_beta; }
void __near store_initialized_alpha(u16 value) { *initialized_alpha = value; }
void __near store_initialized_beta(u16 value) { *initialized_beta = value; }

int __near runtime_probe(u16 near_segment) {
  far_u16p alpha = initialized_alpha;
  far_u16p beta = initialized_beta;
  if (__builtin_ia16_FP_SEG(alpha) != __builtin_ia16_FP_SEG(beta))
    return 1;
  if (__builtin_ia16_FP_SEG(alpha) == near_segment)
    return 2;
  if (__builtin_ia16_FP_OFF(alpha) == __builtin_ia16_FP_OFF(beta))
    return 3;
  if (load_far(alpha) != 0x1357 || load_far(beta) != 0x2468)
    return 4;
  store_far(alpha, 0xa10a);
  store_far(beta, 0xb20b);
  if (load_far(alpha) != 0xa10a || load_far(beta) != 0xb20b)
    return 5;
  if (load_initialized_alpha() != 0xa10a || load_initialized_beta() != 0xb20b)
    return 6;
  store_initialized_alpha(0xc30c);
  store_initialized_beta(0xd40d);
  return load_far(alpha) == 0xc30c && load_far(beta) == 0xd40d ? 0 : 7;
}

// IR-DAG: @far_alpha = addrspace(1) global i16 4951, section ".far.alpha"
// IR-DAG: @far_beta = addrspace(1) global i16 9320, section ".far.beta"
// IR-DAG: @initialized_alpha = global ptr addrspace(1) @far_alpha
// IR-DAG: @initialized_beta = global ptr addrspace(1) @far_beta
// IR-LABEL: define{{.*}} i16 @load_far(ptr addrspace(1)
// IR: load volatile i16, ptr addrspace(1)
// IR-LABEL: define{{.*}} void @store_far(ptr addrspace(1)
// IR: store volatile i16

// ASM-LABEL: load_far:
// ASM: movw %es:(%bx), %ax
// ASM-LABEL: store_far:
// ASM: movw %ax, %es:(%bx)
// ASM-LABEL: runtime_probe:
// ASM-DAG: .reloc {{.*}}, R_386_FAR32, far_alpha
// ASM-DAG: .reloc {{.*}}, R_386_FAR32, far_beta
// ASM-NOT: R_386_SUB16, __ia16_data_base

// OBJ-DAG: R_386_FAR32 far_alpha
// OBJ-DAG: R_386_FAR32 far_beta
// OBJ-NOT: R_386_SUB16 __ia16_data_base
// OBJ-DAG: Name: far_alpha
// OBJ-DAG: Name: far_beta
// OBJ-DAG: Name: initialized_alpha
// OBJ-DAG: Name: initialized_beta
