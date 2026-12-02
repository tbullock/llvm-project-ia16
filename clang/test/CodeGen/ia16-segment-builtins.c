// RUN: %clang_cc1 -triple ia16-unknown-none-elf -emit-llvm -o - %s | FileCheck %s
void __far *make_far(unsigned segment, unsigned offset) {
  return __builtin_ia16_make_far(segment, offset);
}
void __near *make_near(unsigned offset) { return __builtin_ia16_make_near(offset); }
unsigned far_offset(void __far *p) { return __builtin_ia16_FP_OFF(p); }
unsigned far_segment(void __far *p) { return __builtin_ia16_FP_SEG(p); }
unsigned near_segment(void __near *p) { return __builtin_ia16_FP_SEG(p); }
unsigned stack_segment(void __seg_ss *p) { return __builtin_ia16_FP_SEG(p); }
unsigned code_segment(int (*p)(void) __near) { return __builtin_ia16_FP_SEG(p); }
void __far *constant_far(void) { return __builtin_ia16_make_far(0x1234, 0xabcd); }
// CHECK-LABEL: @make_far(
// CHECK: shl i32 {{.*}}, 16
// CHECK: or i32
// CHECK: inttoptr i32 {{.*}} to ptr addrspace(1)
// CHECK-LABEL: @make_near(
// CHECK: inttoptr i16 {{.*}} to ptr
// CHECK-LABEL: @far_offset(
// CHECK: ptrtoint ptr addrspace(1) {{.*}} to i32
// CHECK: trunc i32 {{.*}} to i16
// CHECK-LABEL: @far_segment(
// CHECK: lshr i32 {{.*}}, 16
// CHECK-LABEL: @near_segment(
// CHECK: asm sideeffect "movw %ds, $0", "=r"
// CHECK-LABEL: @stack_segment(
// CHECK: asm sideeffect "movw %ss, $0", "=r"
// CHECK-LABEL: @code_segment(
// CHECK: asm sideeffect "movw %cs, $0", "=r"
// CHECK-LABEL: @constant_far(
// CHECK: ret ptr addrspace(1) inttoptr (i32 305441741 to ptr addrspace(1))
