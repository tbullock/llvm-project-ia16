; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -mtriple=ia16-pc-dos-elf -target-abi=small -code-model=small -filetype=obj %t/small.ll -o %t.small.o
; RUN: llc -mtriple=ia16-pc-dos-elf -target-abi=huge -code-model=large -filetype=obj %t/huge.ll -o %t.huge.o
; RUN: not llc -mtriple=ia16-pc-dos-elf -target-abi=small -code-model=small %t/legacy.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LAYOUT
; RUN: not llc -mtriple=ia16-pc-dos-elf -target-abi=huge -code-model=large %t/legacy.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LAYOUT
; LAYOUT: IA-16 input data layout does not match its memory-model ABI
; All original integer-width constants remain covered by normal six guests.
; These controls guard exact selected small vs huge admission; no backend relaxation.
;--- small.ll
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-pc-dos-elf"
@raw_wide = global ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2))
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-memory-model", !"small"}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- huge.ll
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-pc-dos-elf"
@raw_wide = global ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2))
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- legacy.ll
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-ni:2"
@raw_wide = global ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2))
