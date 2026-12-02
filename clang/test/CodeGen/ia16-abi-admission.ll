; REQUIRES: ia16-registered-target, x86-registered-target
; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: not %clang_cc1 -triple ia16-pc-dos-elf -x ir -emit-obj %t/missing.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not %clang_cc1 -triple ia16-pc-dos-elf -x ir -emit-obj %t/old.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not %clang_cc1 -triple ia16-pc-dos-elf -x ir -emit-obj %t/wrong.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not %clang_cc1 -triple ia16-pc-dos-elf -x ir -emit-obj %t/wide.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: %clang_cc1 -triple ia16-pc-dos-elf -x ir -emit-obj %t/current.ll -o /dev/null
; RUN: %clang_cc1 -triple ia16-pc-dos-elf -x ir -emit-obj %t/bare.ll -o /dev/null
; RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -x ir -emit-obj %t/other.ll -o /dev/null
; CHECK: IA-16 model-tagged IR requires ia16-abi-version 0.5; re-emit IR
;--- missing.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @legacy() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"target-abi", !"small"}
;--- old.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i32 1024}
;--- wrong.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", !"0.5"}
;--- wide.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i64 1280}
;--- current.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- bare.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
;--- other.ll
target triple = "x86_64-unknown-linux-gnu"
define i32 @entry() { ret i32 7 }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-abi-version", !"unrelated"}
