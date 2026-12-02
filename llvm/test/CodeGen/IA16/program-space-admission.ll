; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -target-abi=medium -verify-machineinstrs %t/current.ll -o %t.s
; RUN: not llc -target-abi=medium %t/legacy.ll -o /dev/null 2>&1 | FileCheck %s
; CHECK: IA-16 input data layout does not match its memory-model ABI
;--- current.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"medium"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- legacy.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"medium"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
