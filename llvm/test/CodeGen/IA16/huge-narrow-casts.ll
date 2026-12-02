; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -verify-machineinstrs %s -o - | FileCheck %s
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
; Normalized huge pointers need rebasing to the destination implicit segment.
; CHECK-LABEL: stack_offset:
; CHECK: movw %ss,
; CHECK: subw
; CHECK: shlw
; CHECK: addw
define ptr addrspace(3) @stack_offset(ptr addrspace(2) %p) {
  %q = addrspacecast ptr addrspace(2) %p to ptr addrspace(3)
  ret ptr addrspace(3) %q
}
; CHECK-LABEL: data_offset:
; CHECK: movw %ds,
; CHECK: subw
; CHECK: shlw
; CHECK: addw
define ptr @data_offset(ptr addrspace(2) %p) {
  %q = addrspacecast ptr addrspace(2) %p to ptr
  ret ptr %q
}
; CHECK-LABEL: null_offset:
; CHECK: movw $0, %ax
define ptr addrspace(3) @null_offset() {
  ret ptr addrspace(3) addrspacecast (ptr addrspace(2) null to ptr addrspace(3))
}
