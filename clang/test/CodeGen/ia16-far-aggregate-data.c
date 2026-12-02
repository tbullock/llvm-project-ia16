// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -O2 -S -mllvm -verify-machineinstrs -o - %s \
// RUN:   | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 \
// RUN:   -mcmodel=large -O2 -S -mllvm -verify-machineinstrs -o - %s \
// RUN:   | FileCheck %s --check-prefix=LARGE
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 \
// RUN:   -mcmodel=compact -O2 -emit-obj -o %t.compact.o %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 \
// RUN:   -mcmodel=large -O2 -emit-obj -o %t.large.o %s

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef __builtin_va_list va_list;

struct packet {
  u16 head;
  u8 bytes[5];
  u32 tail;
};

volatile struct packet __far far_alpha __attribute__((section(".far.alpha"))) =
    {0x1234, {1, 2, 3, 4, 5}, 0x56789abcUL};
volatile struct packet __far far_beta __attribute__((section(".far.beta"))) =
    {0, {0, 0, 0, 0, 0}, 0};

__attribute__((noinline)) void copy_far(struct packet __far *dst,
                                        const struct packet __far *src) {
  *dst = *src;
}

__attribute__((noinline)) void copy_to_stack(struct packet __seg_ss *dst,
                                             const struct packet __far *src) {
  *dst = *src;
}

__attribute__((noinline)) void copy_from_stack(struct packet __far *dst,
                                               const struct packet __seg_ss *src) {
  *dst = *src;
}

__attribute__((noinline)) u16 variadic_packet(int marker, ...) {
  va_list ap;
  __builtin_va_start(ap, marker);
  struct packet value = __builtin_va_arg(ap, struct packet);
  __builtin_va_end(ap);
  return value.head + value.bytes[0] + value.bytes[4] + (u16)value.tail;
}

int __near runtime_probe(u16 near_segment, struct packet __far *alpha,
                         struct packet __far *beta) {
  struct packet local;
  if (__builtin_ia16_FP_SEG(alpha) == __builtin_ia16_FP_SEG(beta) ||
      __builtin_ia16_FP_SEG(alpha) == near_segment ||
      __builtin_ia16_FP_SEG(beta) == near_segment)
    return 1;
  if (alpha->head != 0x1234 || alpha->bytes[0] != 1 ||
      alpha->bytes[4] != 5 || alpha->tail != 0x56789abcUL)
    return 2;
  copy_far(beta, alpha);
  if (beta->head != 0x1234 || beta->tail != 0x56789abcUL)
    return 3;
  copy_to_stack((struct packet __seg_ss *)&local,
                (const struct packet __far *)beta);
  local.head ^= 0xffff;
  local.bytes[2] = 9;
  local.tail += 0x01020304UL;
  copy_from_stack(beta, (const struct packet __seg_ss *)&local);
  if (beta->head != (u16)(0x1234 ^ 0xffff) || beta->bytes[2] != 9 ||
      beta->tail != 0x577a9dc0UL)
    return 4;
  return variadic_packet(7, local) ==
                 (u16)((0x1234 ^ 0xffff) + 1 + 5 + 0x9dc0)
             ? 0
             : 5;
}

// IR-DAG: @far_alpha = addrspace(1) global {{.*}}, section ".far.alpha"
// IR-DAG: @far_beta = addrspace(1) global {{.*}}, section ".far.beta"
// IR-LABEL: define{{.*}} void @copy_far(ptr addrspace(1){{.*}}, ptr addrspace(1)
// IR: call addrspace({{[45]}}) void @llvm.memcpy.p1.p1.i32({{.*}}i32 12
// IR-LABEL: define{{.*}} void @copy_to_stack(ptr addrspace(3){{.*}}, ptr addrspace(1)
// IR: call addrspace({{[45]}}) void @llvm.memcpy.p3.p1.i32({{.*}}i32 12
// IR-LABEL: define{{.*}} void @copy_from_stack(ptr addrspace(1){{.*}}, ptr addrspace(3)
// IR: call addrspace({{[45]}}) void @llvm.memcpy.p1.p3.i32({{.*}}i32 12
// IR-LABEL: define{{.*}} i16 @variadic_packet
// IR: call addrspace({{[45]}}) void @llvm.va_start.p1
// IR: getelementptr inbounds i8, ptr addrspace(1) {{.*}}, i32 12
// IR: call addrspace({{[45]}}) void @llvm.memcpy.p1.p1.i32({{.*}}i32 12

// ASM-LABEL: copy_far:
// ASM: movw %es:({{%[a-z]+}}),
// ASM: movw {{.*}}, %es:({{%[a-z]+}})
// ASM-LABEL: copy_to_stack:
// ASM: movw %es:({{%[a-z]+}}),
// ASM: movw {{.*}}, %ss:({{%[a-z]+}})
// ASM-LABEL: copy_from_stack:
// ASM: movw %ss:({{%[a-z]+}}),
// ASM: movw {{.*}}, %es:({{%[a-z]+}})
// ASM-LABEL: variadic_packet:
// ASM: movw %ss,
// ASM: movw %es:{{.*}},

// LARGE-LABEL: copy_far:
// LARGE: movw %es:({{%[a-z]+}}),
// LARGE: movw {{.*}}, %es:({{%[a-z]+}})
// LARGE: lretw
// LARGE-LABEL: variadic_packet:
// LARGE: movw %ss,
// LARGE: movw %es:{{.*}},
// LARGE: lretw
