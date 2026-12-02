; RUN: opt -passes=instcombine -S %s | FileCheck %s

target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

; The near offset alone cannot describe a far address: the cast supplies DS.
define ptr addrspace(1) @near_to_far(ptr %p) {
; CHECK-LABEL: @near_to_far(
; CHECK: addrspacecast ptr %p to ptr addrspace(1)
  %far = addrspacecast ptr %p to ptr addrspace(1)
  ret ptr addrspace(1) %far
}

; The far segment cannot be discarded before comparing with another far value.
define i1 @compare_far(ptr %p, ptr addrspace(1) %q) {
; CHECK-LABEL: @compare_far(
; CHECK: [[FAR:%.*]] = addrspacecast ptr %p to ptr addrspace(1)
; CHECK: icmp eq ptr addrspace(1) %q, [[FAR]]
  %far = addrspacecast ptr %p to ptr addrspace(1)
  %equal = icmp eq ptr addrspace(1) %far, %q
  ret i1 %equal
}

; DS-relative and SS-relative near pointers require different segment sources.
define ptr addrspace(1) @stack_to_far(ptr addrspace(3) %p) {
; CHECK-LABEL: @stack_to_far(
; CHECK: addrspacecast ptr addrspace(3) %p to ptr addrspace(1)
  %far = addrspacecast ptr addrspace(3) %p to ptr addrspace(1)
  ret ptr addrspace(1) %far
}

; A far-to-near conversion remains explicit until the backend applies its
; documented segment-match precondition.
define ptr @far_to_near(ptr addrspace(1) %p) {
; CHECK-LABEL: @far_to_near(
; CHECK: addrspacecast ptr addrspace(1) %p to ptr
  %near = addrspacecast ptr addrspace(1) %p to ptr
  ret ptr %near
}
