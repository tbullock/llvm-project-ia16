; REQUIRES: ia16-registered-target
; RUN: llvm-as %s -o %t.bc
; RUN: llvm-lto2 run %t.bc -r %t.bc,f,px -o %t.full
; RUN: llvm-readobj --relocations %t.full.0 | FileCheck %s
; RUN: opt -module-summary %s -o %t.thin.bc
; RUN: llvm-lto2 run %t.thin.bc -r %t.thin.bc,f,px -o %t.thin
; RUN: llvm-readobj --relocations %t.thin.1 | FileCheck %s
; RUN: llvm-lto -exported-symbol=f -o %t.legacy %t.bc
; RUN: llvm-readobj --relocations %t.legacy | FileCheck %s
; RUN: llvm-lto -list-symbols-only %t.bc | FileCheck %s --check-prefix=SYMBOL
; RUN: opt --thinlto-bc %s -thin-link-bitcode-file=%t.min.bc -o %t.full.bc
; RUN: not llvm-lto2 run %t.min.bc -r %t.min.bc,f,px -o %t.min 2>&1 | FileCheck %s --check-prefix=MINIMIZED
; MINIMIZED: IA-16 LTO requires full bitcode with ABI metadata
; CHECK: R_386_PHUGE_ABI
; SYMBOL: f
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
