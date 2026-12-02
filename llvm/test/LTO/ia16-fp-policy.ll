; REQUIRES: ia16-registered-target, x86-registered-target
; RUN: split-file %s %t
; RUN: llvm-as %t/auto.ll -o %t/auto.bc
; RUN: not llvm-lto2 run %t/auto.bc -r %t/auto.bc,entry,px -o %t/out 2>&1 | FileCheck %s --check-prefix=NATIVE
; RUN: sed 's/!"auto"/!"required"/' %t/auto.ll > %t/required.ll
; RUN: llvm-as %t/required.ll -o %t/required.bc
; RUN: not llvm-lto2 run %t/required.bc -r %t/required.bc,entry,px -o %t/out 2>&1 | FileCheck %s --check-prefix=NATIVE
; RUN: sed 's/ia16-pc-dos-elf/x86_64-unknown-linux-gnu/' %t/auto.ll > %t/hidden.ll
; RUN: llvm-as %t/hidden.ll -o %t/hidden.bc
; RUN: not llvm-lto -list-symbols-only %t/hidden.bc 2>&1 | FileCheck %s --check-prefix=NATIVE
; RUN: sed 's/!"auto"/!"soft"/' %t/auto.ll > %t/soft.ll
; RUN: llvm-as %t/soft.ll -o %t/soft.bc
; RUN: llvm-lto2 run %t/soft.bc -r %t/soft.bc,entry,px -o %t/soft-out
; RUN: sed 's/i32 1, !"ia16-fp-policy"/i32 2, !"ia16-fp-policy"/' %t/soft.ll > %t/weak.ll
; RUN: llvm-as %t/weak.ll -o %t/weak.bc
; RUN: not llvm-lto -list-symbols-only %t/weak.bc 2>&1 | FileCheck %s --check-prefix=INVALID
; RUN: sed 's/!"auto"/i32 1/' %t/auto.ll > %t/malformed.ll
; RUN: llvm-as %t/malformed.ll -o %t/malformed.bc
; RUN: not llvm-lto -list-symbols-only %t/malformed.bc 2>&1 | FileCheck %s --check-prefix=INVALID
; RUN: sed 's/!0, !1/!0, !1, !1/' %t/soft.ll > %t/duplicate.ll
; RUN: llvm-as -disable-verify %t/duplicate.ll -o %t/duplicate.bc
; RUN: not llvm-lto -list-symbols-only %t/duplicate.bc 2>&1 | FileCheck %s --check-prefix=INVALID
; RUN: llvm-as %t/note-only.ll -o %t/note-only.bc
; RUN: not llvm-lto -list-symbols-only %t/note-only.bc 2>&1 | FileCheck %s --check-prefix=NATIVE
; RUN: llvm-as %t/ordinary-descriptor.ll -o %t/ordinary-descriptor.bc
; RUN: llvm-lto2 run %t/ordinary-descriptor.bc -r %t/ordinary-descriptor.bc,entry,px -r %t/ordinary-descriptor.bc,_GLOBAL_OFFSET_TABLE_, -o %t/ordinary-out
; NATIVE: IA-16 automatic/required FP runtime requires native object input
; INVALID: invalid IA-16 FP policy module flag
;--- auto.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"ia16-abi-version", i32 1280}
!1 = !{i32 1, !"ia16-fp-policy", !"auto"}
;--- note-only.ll
target triple = "i386-unknown-linux-gnu"
target datalayout = "e-m:e-p:32:32-p270:32:32-p271:32:32-p272:64:64-i128:128-f64:32:64-f80:32-n8:16:32-S128"
module asm ".asciz \22IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small\22"
define void @entry() { ret void }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- ordinary-descriptor.ll
target triple = "i386-unknown-linux-gnu"
target datalayout = "e-m:e-p:32:32-p270:32:32-p271:32:32-p272:64:64-i128:128-f64:32:64-f80:32-n8:16:32-S128"
module asm ".pushsection .rodata\0A.asciz \22IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small\22\0A.popsection"
define void @entry() { ret void }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"wchar_size", i32 4}
