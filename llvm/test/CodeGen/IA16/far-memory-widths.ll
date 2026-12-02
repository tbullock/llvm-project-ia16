; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s
 target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
; CHECK-LABEL: bit_signed:
; CHECK: pushw %es
; CHECK: movb %es:
; CHECK: popw %es
; CHECK: andb
 define i16 @bit_signed(ptr addrspace(1) %p) nounwind {
 %v = load i1, ptr addrspace(1) %p
 %r = sext i1 %v to i16
 ret i16 %r
 }
; CHECK-LABEL: bit_store:
; CHECK: andb
; CHECK: pushw %es
; CHECK: movb {{.*}}, %es:
; CHECK: popw %es
 define void @bit_store(ptr addrspace(1) %p, i16 %v) nounwind {
 %b = trunc i16 %v to i1
 store i1 %b, ptr addrspace(1) %p
 ret void
 }
; CHECK-LABEL: odd_width:
; CHECK-DAG: movw %es:
; CHECK-DAG: movb %es:
 define i32 @odd_width(ptr addrspace(1) %p) nounwind {
 %v = load i24, ptr addrspace(1) %p, align 1
 %r = zext i24 %v to i32
 ret i32 %r
 }
; CHECK-LABEL: two_signed:
; CHECK: movb %es:
; CHECK: andb
 define i16 @two_signed(ptr addrspace(1) %p) nounwind {
 %v = load i2, ptr addrspace(1) %p
 %r = sext i2 %v to i16
 ret i16 %r
 }
; CHECK-LABEL: nine_signed:
; CHECK: movw %es:
; CHECK: andw
 define i16 @nine_signed(ptr addrspace(1) %p) nounwind {
 %v = load i9, ptr addrspace(1) %p
 %r = sext i9 %v to i16
 ret i16 %r
 }
; CHECK-LABEL: nine_store:
; CHECK: andw
; CHECK: movw {{.*}}, %es:
 define void @nine_store(ptr addrspace(1) %p, i16 %v) nounwind {
 %b = trunc i16 %v to i9
 store i9 %b, ptr addrspace(1) %p
 ret void
 }
