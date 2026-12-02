; REQUIRES: ia16-registered-target, x86-registered-target
; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llvm-as %t/missing.ll -o %t/missing.bc
; RUN: llvm-as %t/old.ll -o %t/old.bc
; RUN: llvm-as %t/wrong.ll -o %t/wrong.bc
; RUN: llvm-as %t/wide.ll -o %t/wide.bc
; RUN: llvm-as %t/current.ll -o %t/current.bc
; RUN: llvm-as %t/bare.ll -o %t/bare.bc
; RUN: llvm-as %t/other.ll -o %t/other.bc
; RUN: not llvm-lto2 run %t/missing.bc %t/current.bc -r %t/missing.bc,legacy,px -r %t/current.bc,entry,px -o %t/merge 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto2 run %t/old.bc -r %t/old.bc,entry,px -o %t/old-out 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto2 run %t/wrong.bc -r %t/wrong.bc,entry,px -o %t/wrong-out 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto2 run %t/wide.bc -r %t/wide.bc,entry,px -o %t/wide-out 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto2 run %t/bare.bc -r %t/bare.bc,entry,px -o %t/bare-out 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto -exported-symbol=legacy %t/missing.bc -o %t/legacy-out 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto -exported-symbol=entry %t/old.bc -o %t/legacy-old 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto -list-symbols-only %t/wrong.bc 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: opt -module-summary %t/missing.ll -o %t/missing-thin.bc
; RUN: opt -module-summary %t/current.ll -o %t/current-thin.bc
; RUN: not llvm-lto2 run %t/missing-thin.bc %t/current-thin.bc -r %t/missing-thin.bc,legacy,px -r %t/current-thin.bc,entry,px -o %t/thin-merge 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto -thinlto-action=run %t/missing-thin.bc 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto -thinlto-action=codegen %t/missing-thin.bc -o %t/missing.o 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not llvm-lto -thinlto-action=optimize %t/missing-thin.bc -o %t/missing-opt.bc 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: llvm-lto2 run %t/current.bc -r %t/current.bc,entry,px -o %t/current-out
; RUN: llvm-lto2 run %t/current-thin.bc -r %t/current-thin.bc,entry,px -o %t/current-thin-out
; RUN: llvm-lto -exported-symbol=entry %t/current.bc -o %t/current-legacy
; RUN: llvm-lto -thinlto-action=run %t/current-thin.bc
; RUN: llvm-lto2 run %t/other.bc -r %t/other.bc,entry,px -o %t/other-out
; RUN: llvm-lto -exported-symbol=entry %t/other.bc -o %t/other-legacy
; RUN: llc %t/other.ll -o /dev/null
; RUN: llc %t/bare.ll -o /dev/null
; RUN: not llc %t/missing.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=IR
; RUN: not llc %t/old.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=IR
; RUN: not llc %t/wrong.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=IR
; RUN: not llc %t/wide.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=IR
; RUN: llc %t/current.ll -o /dev/null
; REJECT: IA-16 bitcode requires ia16-abi-version 0.5; re-emit IR
; IR: IA-16 model-tagged IR requires ia16-abi-version 0.5; re-emit IR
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
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
define i32 @entry() { ret i32 7 }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-abi-version", !"unrelated"}
