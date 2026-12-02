; REQUIRES: ia16
; RUN: llvm-as %s -o %t.full.bc
; RUN: ld.lld --entry=entry %t.full.bc -o %t.full.elf
; RUN: llvm-readelf -h %t.full.elf | FileCheck %s
; RUN: opt -module-summary %s -o %t.thin.bc
; RUN: ld.lld --entry=entry %t.thin.bc -o %t.thin.elf
; RUN: llvm-readelf -h %t.thin.elf | FileCheck %s
; CHECK: Machine:{{.*}}Intel 80386
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1, !2}
!0 = !{i32 1, !"ia16-abi-version", i32 1280}
!1 = !{i32 1, !"ia16-memory-model", !"small"}
!2 = !{i32 1, !"ia16-protected-mode", i32 0}
