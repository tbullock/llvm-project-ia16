; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -verify-machineinstrs < %s | FileCheck %s
; A near memcpy call has two 16-bit pointers and a 32-bit size (8 argument bytes).
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
declare void @llvm.memcpy.p0.p0.i32(ptr, ptr, i32, i1 immarg)
declare void @after()
; CHECK-LABEL: copy:
; CHECK: callw memcpy
; CHECK: addw $8, %sp
; CHECK: callw after
define void @copy(ptr %dst, ptr %src, i32 %count) {
  call void @llvm.memcpy.p0.p0.i32(ptr %dst, ptr %src, i32 %count, i1 false)
  call void @after()
  ret void
}
