; Native word carry/borrow instruction selection.
; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -O0 -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i80186 -O0 -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i80286 -O0 -verify-machineinstrs %s -o - | FileCheck %s
; Paired configured C runtime covers O0/O2/Os and cross-TU pressure.
target triple = "ia16-pc-dos-elf"
; CHECK-LABEL: add32:
; CHECK: addw
; CHECK-NOT: cmpw
; CHECK-NOT: j{{[a-z]+}}
; CHECK: adcw
; CHECK: retw
define i32 @add32(i32 %a, i32 %b) {
  %r = add i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: sub32:
; CHECK: subw
; CHECK-NOT: cmpw
; CHECK-NOT: j{{[a-z]+}}
; CHECK: sbbw
; CHECK: retw
define i32 @sub32(i32 %a, i32 %b) {
  %r = sub i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: add64:
; CHECK: addw
; CHECK: adcw
; CHECK: adcw
; CHECK: adcw
; CHECK: retw
define void @add64(ptr addrspace(3) noalias sret(i64) align 2 %out, i64 %a, i64 %b) {
  %r = add i64 %a, %b
  store i64 %r, ptr addrspace(3) %out, align 2
  ret void
}
; CHECK-LABEL: sub64:
; CHECK: subw
; CHECK: sbbw
; CHECK: sbbw
; CHECK: sbbw
; CHECK: retw
define void @sub64(ptr addrspace(3) noalias sret(i64) align 2 %out, i64 %a, i64 %b) {
  %r = sub i64 %a, %b
  store i64 %r, ptr addrspace(3) %out, align 2
  ret void
}
define i32 @add_pressure(i32 %a, i32 %b, i16 %p, i16 %q, i16 %r, i16 %s) {
  %sum = add i32 %a, %b
  %x0 = xor i16 %p, %q
  %x1 = xor i16 %x0, %r
  %x2 = xor i16 %x1, %s
  %wide = zext i16 %x2 to i32
  %out = xor i32 %sum, %wide
  ret i32 %out
}
