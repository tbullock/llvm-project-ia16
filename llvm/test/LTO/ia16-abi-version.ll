; RUN: split-file %s %t
; RUN: llvm-as %t/v4.ll -o %t/v4.bc
; RUN: llvm-as %t/v5.ll -o %t/v5.bc
; RUN: not llvm-link %t/v4.bc %t/v5.bc -o %t/mixed.bc 2>&1 | FileCheck %s
; CHECK: linking module flags 'ia16-abi-version': IDs have conflicting values
;--- v4.ll
target triple = "ia16-pc-dos-elf"
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-abi-version", i32 1024}
;--- v5.ll
target triple = "ia16-pc-dos-elf"
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-abi-version", i32 1280}
