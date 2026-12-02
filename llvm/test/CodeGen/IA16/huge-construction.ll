; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=ia16 -O0 -verify-machineinstrs < %s | FileCheck %s
; Direct LLVM IR clients must get the same canonical construction as Clang.
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
; CHECK-LABEL: constant:
; CHECK: movw $0, %ax
; CHECK: movw $4662, %dx
; CHECK: retw
define ptr addrspace(2) @constant() {
  ret ptr addrspace(2) inttoptr (i32 305397792 to ptr addrspace(2))
}
; CHECK-LABEL: dynamic:
; CHECK: movw $15,
; CHECK: andw
; CHECK: retw
define ptr addrspace(2) @dynamic(i32 %bits) {
  %p = inttoptr i32 %bits to ptr addrspace(2)
  ret ptr addrspace(2) %p
}
; CHECK-LABEL: far:
; CHECK-NOT: movw $15,
; CHECK: retw
define ptr addrspace(1) @far(i32 %bits) {
  %p = inttoptr i32 %bits to ptr addrspace(1)
  ret ptr addrspace(1) %p
}
