; REQUIRES: ia16-registered-target
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -o /dev/null %s 2>&1 | FileCheck %s
; CHECK: IA-16 huge pointer conversion is unsupported in protected mode
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define ptr addrspace(2) @invalid(ptr addrspace(1) %p) {
  %h = addrspacecast ptr addrspace(1) %p to ptr addrspace(2)
  ret ptr addrspace(2) %h
}
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
