// Whole aggregate arguments use existing inreg coercion without scalar splitting.
// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=FAR
#define R __attribute__((regparmcall,noinline))
struct a1 { unsigned char b; };
struct a2 { unsigned short w; };
struct a3 { unsigned char b[3]; };
struct a4 { unsigned short lo, hi; };
struct a6 { unsigned short a, b, c; };
R unsigned one(struct a1 p) { return p.b; }
// IR-LABEL: define{{.*}} x86_regcallcc i16 @one(i16 inreg
R unsigned two(struct a2 p) { return p.w; }
// IR-LABEL: define{{.*}} x86_regcallcc i16 @two(i16 inreg
R unsigned three(struct a3 p) { return p.b[0]; }
// IR-LABEL: define{{.*}} x86_regcallcc i16 @three(ptr{{.*}} byval(%struct.a3)
R unsigned four(struct a4 p) { return p.hi; }
// IR-LABEL: define{{.*}} x86_regcallcc i16 @four(i32 inreg
// ASM-LABEL: four:
// ASM: movw %dx, %ax
// ASM: retw
// FAR-LABEL: four:
// FAR: movw %dx, %ax
// FAR: lretw
R unsigned six(struct a6 p) { return p.c; }
// IR-LABEL: define{{.*}} x86_regcallcc i16 @six(ptr{{.*}} byval(%struct.a6)
R unsigned word_then_four(unsigned x,struct a4 p,unsigned y) { return p.hi; }
// ASM-LABEL: word_then_four:
// ASM: {{(movw|andw)}} %cx, %ax
// ASM: retw $2
// FAR-LABEL: word_then_four:
// FAR: {{(movw|andw)}} %cx, %ax
// FAR: lretw $2
R unsigned word_then_scalar32(unsigned x,unsigned long p,unsigned y) { return (unsigned)p; }
// ASM-LABEL: word_then_scalar32:
// ASM: movw 4(%bp), %ax
// ASM: retw $6
// FAR-LABEL: word_then_scalar32:
// FAR: movw 6(%bp), %ax
// FAR: lretw $6
R unsigned two_words_then_four(unsigned x,unsigned y,struct a4 p,unsigned z) { return p.hi; }
// ASM-LABEL: two_words_then_four:
// ASM: movw 6(%bp), %ax
// ASM: retw $6
// FAR-LABEL: two_words_then_four:
// FAR: movw 8(%bp), %ax
// FAR: lretw $6
R unsigned two_words_then_one(unsigned x,unsigned y,struct a1 p) { return p.b; }
// ASM-LABEL: two_words_then_one:
// ASM: {{(movw|andw)}} %cx, %ax
// ASM: retw
// FAR-LABEL: two_words_then_one:
// FAR: {{(movw|andw)}} %cx, %ax
// FAR: lretw
R unsigned three_words_then_one(unsigned x,unsigned y,unsigned z,struct a1 p) { return p.b; }
// ASM-LABEL: three_words_then_one:
// ASM: mov{{[bw]}} 4(%bp), %{{[a-d][lx]}}
// ASM: retw $2
// FAR-LABEL: three_words_then_one:
// FAR: mov{{[bw]}} 6(%bp), %{{[a-d][lx]}}
// FAR: lretw $2
R unsigned three_stops_registers(struct a3 p,unsigned y) { return y; }
// ASM-LABEL: three_stops_registers:
// ASM: movw 8(%bp), %ax
// ASM: retw $6
// FAR-LABEL: three_stops_registers:
// FAR: movw 10(%bp), %ax
// FAR: lretw $6
unsigned __attribute__((cdecl,noinline)) cdecl_four(struct a4 p) { return p.hi; }
// IR-LABEL: define{{.*}} i16 @cdecl_four(i32
// IR-NOT: inreg
// ASM-LABEL: cdecl_four:
// ASM: movw 6(%bp), %ax
// ASM: retw
unsigned __attribute__((stdcall,noinline)) stdcall_four(struct a4 p) { return p.hi; }
// IR-LABEL: define{{.*}} x86_stdcallcc i16 @stdcall_four(i32
// IR-NOT: inreg
// ASM-LABEL: stdcall_four:
// ASM: movw 6(%bp), %ax
// ASM: retw $4
R unsigned variadic_four(unsigned x,struct a4 p,...) { return p.hi; }
// IR-LABEL: define{{.*}} i16 @variadic_four(i16{{.*}}, i32{{.*}}, ...)
// IR-NOT: inreg
// ASM-LABEL: variadic_four:
// ASM: movw 8(%bp), %ax
// ASM: retw
extern R unsigned external_four(struct a4);
extern R unsigned external_after_four(unsigned,struct a4,unsigned);
R unsigned call_four(struct a4 p) { return external_four(p); }
// IR-LABEL: define{{.*}} @call_four(
// IR: call{{.*}} @external_four(i32 inreg
R unsigned call_after_four(unsigned x,struct a4 p,unsigned y) { return external_after_four(x,p,y); }
// IR-LABEL: define{{.*}} @call_after_four(
// IR: call{{.*}} @external_after_four(i16{{.*}}, i32 inreg{{.*}}, i16
