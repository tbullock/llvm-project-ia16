// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -S -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -emit-obj -o %t %s

unsigned fixed(unsigned x) {
  asm volatile("incw %0" : "+a"(x) : "b"(x), "c"(x), "d"(x), "S"(x), "D"(x));
  return x;
}
// IR: asm sideeffect "incw $0", "={ax},{bx},{cx},{dx},{si},{di},0"
// ASM-LABEL: fixed:
// ASM: incw %ax

unsigned char byte(unsigned char x) {
  asm("incb %0" : "+b"(x));
  return x;
}
// ASM-LABEL: byte:
// ASM: incb %bl

unsigned general(unsigned x) {
  asm("incw %0" : "+r"(x));
  asm("incw %0" : "+q"(x));
  asm("incw %0" : "+R"(x));
  return x;
}
// IR: asm "incw $0", "=r,0"
// IR: asm "incw $0", "=q,0"
// IR: asm "incw $0", "=R,0"
// ASM-LABEL: general:
// ASM: incw %{{[a-d]x|si|di}}
// ASM: incw %{{[a-d]x}}
// ASM: incw %{{[a-d]x|si|di}}

unsigned long pair(unsigned long x) {
  asm("notw %0" : "+A"(x));
  return x;
}
// IR: call addrspace(0) i32 asm "notw $0", "=A,0"(i32
// ASM-LABEL: pair:
// ASM: notw %ax
// ASM: movw %dx,

void immediate(void) {
  asm volatile("# %0 %1 %2 %3 %4 %5 %6" : :
               "I"(0), "I"(31), "J"(0), "K"(-128), "K"(127), "L"(0), "L"(255));
}
// IR: asm sideeffect "# $0 $1 $2 $3 $4 $5 $6", "I,I,J,K,K,L,L"
// ASM-LABEL: immediate:
// ASM: # $0 $31 $0 $-128 $127 $0 $255

void narrow_immediate(void) {
  asm volatile("# %0 %1 %2" : : "L"((unsigned char)255),
               "L"((unsigned char)128), "K"((signed char)-128));
}
// IR: asm sideeffect "# $0 $1 $2", "L,L,K"(i8 -1, i8 -128, i8 -128)
// ASM-LABEL: narrow_immediate:
// ASM: # $255 $128 $-128
