; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llvm-as %t/small.ll -o %t/good.bc
; RUN: llvm-lto2 dump-symtab %t/good.bc | FileCheck %s --check-prefix=GOOD
; RUN: not llvm-lto -list-symbols-only %t/good.bc 2>&1 | FileCheck %s --check-prefix=LEGACY
; RUN: sed 's/i32 1, !"ia16-runtime-identity"/i32 2, !"ia16-runtime-identity"/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=SHAPE
; RUN: sed 's/!"IA16-RT:[^"]*"/i32 7/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=SHAPE
; RUN: sed 's/!3, !4,/!3, !4, !4,/' %t/small.ll | llvm-as -disable-verify -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=DUPLICATE
; RUN: sed 's/fp=soft/fp=auto/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=POLICY
; RUN: sed 's/model=small/model=large/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=MODEL
; RUN: sed 's/"ia16-protected-mode", i32 1/"ia16-protected-mode", i32 0/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=MODE
; RUN: sed 's/i32 1280/i32 1536/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=MODE
; RUN: sed 's/-P4-/-P5-/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=LAYOUT
; RUN: sed 's/, !5}/}/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=FP
; RUN: sed 's/addrspace(4) {/addrspace(4) "target-cpu"="i8086" {/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 dump-symtab %t/bad.bc 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: not llvm-lto2 run -override-triple=i386-unknown-none-elf %t/good.bc -r %t/good.bc,entry,px -o %t/out 2>&1 | FileCheck %s --check-prefix=OVERRIDE
; RUN: sed 's/ia16-unknown-none-elf/i386-unknown-none-elf/' %t/small.ll | llvm-as -o %t/bad.bc
; RUN: not llvm-lto2 run -override-triple=ia16-unknown-none-elf %t/bad.bc -r %t/bad.bc,entry,px -o %t/out 2>&1 | FileCheck %s --check-prefix=TRIPLE
; GOOD: entry
; LEGACY: IA-16 PMTEST bitcode requires a linker with explicit runtime selection
; SHAPE: IA-16 runtime identity requires an Error string module flag
; DUPLICATE: invalid IA-16 runtime identity module flag
; POLICY: unsupported IA-16 PMTEST bitcode runtime identity
; MODEL: IA-16 PMTEST runtime identity disagrees with the memory model or target ABI
; MODE: IA-16 PMTEST runtime identity requires matching protected mode and ABI version
; LAYOUT: IA-16 PMTEST runtime identity disagrees with the input data layout
; FP: IA-16 PMTEST bitcode requires an explicit software FP policy
; CPU: IA-16 PMTEST bitcode requires an 80286 function target CPU
; OVERRIDE: cannot override an IA-16 PMTEST runtime with a different target
; TRIPLE: IA-16 PMTEST runtime identity requires an IA16 input triple
;
;--- small.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1, !2, !3, !4, !5}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-memory-model", !"small"}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
!4 = !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small"}
!5 = !{i32 1, !"ia16-fp-policy", !"soft"}
