// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s
// CHECK-LABEL: load_word:
// CHECK: pushw %es
// CHECK: movw {{.*}}, %es
// CHECK: movw %es:
// CHECK: popw %es
// CHECK-LABEL: store_word:
// CHECK: pushw %es
// CHECK: movw {{.*}}, %es
// CHECK: movw {{.*}}, %es:
// CHECK: popw %es
// CHECK-LABEL: load_stack:
// CHECK: movw %ss:
// CHECK-LABEL: store_stack:
// CHECK: movw {{.*}}, %ss:
unsigned load_word(const unsigned __far *p) __near { return *p; }
void store_word(unsigned __far *p, unsigned v) __near { *p=v; }
unsigned load_stack(const unsigned __seg_ss *p) __near { return *p; }
void store_stack(unsigned __seg_ss *p, unsigned v) __near { *p=v; }
unsigned load_byte(const unsigned char __far *p) __near { return *p; }
int load_signed(const signed char __far *p) __near { return *p; }
void store_byte(unsigned char __far *p, unsigned v) __near { *p=v; }
unsigned long load_wide(const unsigned long __far *p) __near { return *p; }
void store_wide(unsigned long __far *p, unsigned long v) __near { *p=v; }
unsigned long long load_quad(const unsigned long long __far *p) __near { return *p; }
void store_quad(unsigned long long __far *p, unsigned long long v) __near { *p=v; }
struct block { unsigned x[7]; };
void copy_far(struct block __far *d, const struct block __far *s) __near { *d=*s; }
void copy_to_far(struct block __far *d, const struct block __near *s) __near { *d=*s; }
void copy_from_far(struct block __near *d, const struct block __far *s) __near { *d=*s; }
unsigned long array(unsigned long x) __near { volatile unsigned long a[3]; a[1]=x; return a[1]; }
struct odd_block { unsigned char x[13]; };
void copy_odd(struct odd_block __far *d, const struct odd_block __far *s) __near { *d=*s; }
void copy_stack(struct block __seg_ss *d, const struct block __far *s) __near { *d=*s; }
_Bool load_bool(const _Bool __far *p) __near { return *p; }
void store_bool(_Bool __far *p, _Bool v) __near { *p=v; }
unsigned pressure(volatile unsigned __far *p, volatile unsigned __far *q, unsigned a, unsigned b, unsigned c, unsigned d, unsigned e, unsigned f) __near {
 unsigned x=*p; unsigned y=*q; *p=a+b+c+d+e+f+x; *q=y+x; return *p+*q;
}
extern unsigned __far far_global[8];
unsigned global_read(void) __near { return far_global[3]; }
void global_write(unsigned v) __near { far_global[5]=v; }
unsigned __far *global_address(void) __near { return &far_global[7]; }
extern unsigned __huge huge_global;
unsigned __huge *huge_address(void) __near { return &huge_global; }
void __attribute__((interrupt)) irq_far(void) { far_global[0]=far_global[1]; }
// CHECK-LABEL: irq_far:
// CHECK: movw %es, {{-[0-9]+}}(%bp)
// CHECK: movw {{-[0-9]+}}(%bp), %es
// CHECK: iretw
