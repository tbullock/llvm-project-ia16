; REQUIRES: ia16-registered-target
; Optimizer mechanism plus ABI-consistent llc consumption; frontend covered
; separately by ia16-default-global-as.c. No DOS runtime claim.
; RUN: opt -S -passes='simplifycfg<switch-to-lookup>' -verify-each < %s | FileCheck %s
; RUN: opt -S -passes='simplifycfg<switch-to-lookup>' -verify-each %s -o %t.ll
; RUN: llc -verify-machineinstrs -filetype=obj %t.ll -o %t.o
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

; CHECK: @switch.table.generated_signal_index = private unnamed_addr addrspace(1) constant
define i16 @generated_signal_index(i16 %number) addrspace(4) {
entry:
  switch i16 %number, label %default [
    i16 6, label %case0
    i16 8, label %case1
    i16 4, label %case2
    i16 2, label %case3
    i16 11, label %case4
    i16 15, label %case5
  ]
case0:
  br label %return
case1:
  br label %return
case2:
  br label %return
case3:
  br label %return
case4:
  br label %return
case5:
  br label %return
default:
  br label %return
return:
  %result = phi i16 [ 0, %case0 ], [ 1, %case1 ], [ 2, %case2 ], [ 3, %case3 ], [ 4, %case4 ], [ 5, %case5 ], [ -1, %default ]
  ret i16 %result
}
!llvm.module.flags = !{!0, !99}
!0 = !{i32 1, !"target-abi", !"compact"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
