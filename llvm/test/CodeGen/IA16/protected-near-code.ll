; REQUIRES: ia16-registered-target
; RUN: llc -mcpu=i80286 -verify-machineinstrs -filetype=obj %s -o %t.o
; RUN: llvm-readobj --relocations %t.o | FileCheck %s
; Both executable materialization and a static AS4 initializer retain the
; primary-bank constraint. Far AS5 offsets remain independently movable.
; CHECK-DAG: R_386_PCODE16 near_target
; CHECK-DAG: R_386_PCODE16 near_target
; CHECK-DAG: R_386_OFF16 far_target
; CHECK-DAG: R_386_SEL16 far_target
; CHECK-DAG: R_386_PCALL16 -
; CHECK-DAG: R_386_PCALL16 -
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@saved = global ptr addrspace(4) @near_target
@far_saved = global ptr addrspace(5) @far_target
declare i16 @near_target() addrspace(4)
declare i16 @far_target() addrspace(5)
define ptr addrspace(4) @address() addrspace(5) {
  ret ptr addrspace(4) @near_target
}
define i16 @receive(ptr addrspace(4) %callback) addrspace(5) {
  %result = call addrspace(4) i16 %callback()
  ret i16 %result
}
define i16 @load_and_call() addrspace(5) {
  %callback = load volatile ptr addrspace(4), ptr @saved
  %result = tail call addrspace(4) i16 %callback()
  ret i16 %result
}
!llvm.module.flags = !{!0, !1, !2}
!0 = !{i32 1, !"target-abi", !"medium"}
!1 = !{i32 1, !"ia16-protected-mode", i32 1}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
