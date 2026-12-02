; REQUIRES: ia16-registered-target
; RUN: llvm-as %s -o %t.bc
; RUN: not llvm-lto -list-symbols-only %t.bc 2>&1 | FileCheck %s
; RUN: not llvm-lto2 run %t.bc -r %t.bc,entry,px -o %t.out 2>&1 | FileCheck %s
; RUN: llvm-as %s -o %t.thin.bc
; RUN: not llvm-lto2 run %t.thin.bc -r %t.thin.bc,entry,px -o %t.thin 2>&1 | FileCheck %s
; RUN: not llvm-lto -thinlto-action=run %t.thin.bc 2>&1 | FileCheck %s
; RUN: not llvm-lto -thinlto-action=codegen %t.thin.bc -o %t.o 2>&1 | FileCheck %s
; RUN: not llvm-lto -thinlto-action=optimize %t.thin.bc -o %t.opt.bc 2>&1 | FileCheck %s
; CHECK: IA-16 narrow allocated object exceeds 32767 bytes
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
define internal void @unused() addrspace(4) {
 %p = alloca [32768 x i8], align 2, addrspace(3)
 ret void
}
!llvm.module.flags = !{!0,!1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}

^0 = module: (path: "narrow-object", hash: (0, 0, 0, 0, 0))
^1 = gv: (name: "entry", summaries: (function: (module: ^0, flags: (linkage: external, notEligibleToImport: 0, live: 0, dsoLocal: 0), insts: 1)))
^2 = gv: (name: "unused", summaries: (function: (module: ^0, flags: (linkage: internal, notEligibleToImport: 0, live: 0, dsoLocal: 0), insts: 2)))
