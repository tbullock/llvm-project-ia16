; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -O0 -verify-machineinstrs -o - %s | FileCheck %s
; RUN: llc -mtriple=ia16-pc-dos-elf -O2 -verify-machineinstrs -o - %s | FileCheck %s
; RUN: llc -mtriple=ia16-pc-dos-elf -O2 -verify-machineinstrs -filetype=obj -o %t.o %s
; Scalar transport in explicit near functions, independent of far memory access.
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

define ptr @pointer0(i8 %prefix, ptr %p, i16 %suffix) addrspace(4) {
; CHECK-LABEL: pointer0:
; CHECK-DAG: movw 6(%bp), %ax
; CHECK: retw
  ret ptr %p
}

define ptr addrspace(1) @pointer1(i8 %prefix, ptr addrspace(1) %p, i16 %suffix) addrspace(4) {
; CHECK-LABEL: pointer1:
; CHECK-DAG: movw 6(%bp), %ax
; CHECK-DAG: movw 8(%bp), %dx
; CHECK: retw
  ret ptr addrspace(1) %p
}

define ptr addrspace(2) @pointer2(i8 %prefix, ptr addrspace(2) %p, i16 %suffix) addrspace(4) {
; CHECK-LABEL: pointer2:
; CHECK-DAG: movw 6(%bp), %ax
; CHECK-DAG: movw 8(%bp), %dx
; CHECK: retw
  ret ptr addrspace(2) %p
}

define ptr addrspace(3) @pointer3(i8 %prefix, ptr addrspace(3) %p, i16 %suffix) addrspace(4) {
; CHECK-LABEL: pointer3:
; CHECK-DAG: movw 6(%bp), %ax
; CHECK: retw
  ret ptr addrspace(3) %p
}

define ptr addrspace(4) @pointer4(i8 %prefix, ptr addrspace(4) %p, i16 %suffix) addrspace(4) {
; CHECK-LABEL: pointer4:
; CHECK-DAG: movw 6(%bp), %ax
; CHECK: retw
  ret ptr addrspace(4) %p
}

define ptr addrspace(5) @pointer5(i8 %prefix, ptr addrspace(5) %p, i16 %suffix) addrspace(4) {
; CHECK-LABEL: pointer5:
; CHECK-DAG: movw 6(%bp), %ax
; CHECK-DAG: movw 8(%bp), %dx
; CHECK: retw
  ret ptr addrspace(5) %p
}

define i16 @after_long(i8 %prefix, i32 %value, i16 %suffix) addrspace(4) {
; CHECK-LABEL: after_long:
; CHECK-DAG: movw 10(%bp), %ax
; CHECK: retw
  ret i16 %suffix
}

define i16 @after_longlong(i8 %prefix, i64 %value, i16 %suffix) addrspace(4) {
; CHECK-LABEL: after_longlong:
; CHECK-DAG: movw 14(%bp), %ax
; CHECK: retw
  ret i16 %suffix
}

define i16 @after_float(i8 %prefix, float %value, i16 %suffix) addrspace(4) {
; CHECK-LABEL: after_float:
; CHECK-DAG: movw 10(%bp), %ax
; CHECK: retw
  ret i16 %suffix
}

define i16 @after_double(i8 %prefix, double %value, i16 %suffix) addrspace(4) {
; CHECK-LABEL: after_double:
; CHECK-DAG: movw 14(%bp), %ax
; CHECK: retw
  ret i16 %suffix
}
