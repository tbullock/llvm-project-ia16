; REQUIRES: ia16-registered-target
; RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-abi small -x ir -emit-obj %s -o /dev/null 2>&1 | FileCheck %s
; CHECK: legacy or conflicting IA-16 far-data ABI requires IR re-emission
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @legacy_huge() addrspace(5) { ret i16 0 }
!llvm.module.flags = !{!0, !99}
!0 = !{i32 1, !"ia16-memory-model", !"huge"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
