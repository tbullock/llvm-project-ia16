; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llvm-as %t/wrong-triple.ll -o %t/wrong.bc
; RUN: not llvm-lto2 run %t/wrong.bc -r %t/wrong.bc,f,px -o %t/out 2>&1 | FileCheck %s --check-prefix=TRIPLE
; RUN: not llvm-lto2 run -override-triple=ia16-unknown-none-elf %t/wrong.bc -r %t/wrong.bc,f,px -o %t/out 2>&1 | FileCheck %s --check-prefix=TRIPLE
; RUN: not llvm-lto -list-symbols-only %t/wrong.bc 2>&1 | FileCheck %s --check-prefix=TRIPLE
; TRIPLE: IA-16 protected huge requires an IA16 input triple
; RUN: llvm-as %t/body.ll -o %t/body.bc
; RUN: not llvm-lto2 run %t/body.bc -r %t/body.bc,f,px -o %t/out 2>&1 | FileCheck %s --check-prefix=BODY
; RUN: not llvm-lto -list-symbols-only %t/body.bc 2>&1 | FileCheck %s --check-prefix=BODY
; BODY: IA-16 protected huge code/data conversion is unsupported
; RUN: llvm-as %t/object.ll -o %t/object.bc
; RUN: not llvm-lto2 run %t/object.bc -r %t/object.bc,f,px -o %t/out 2>&1 | FileCheck %s --check-prefix=SIZE
; RUN: not llvm-lto -list-symbols-only %t/object.bc 2>&1 | FileCheck %s --check-prefix=SIZE
; SIZE: narrow allocated object exceeds 32767 bytes
; RUN: llvm-as %t/ordinary.ll -o %t/ordinary.bc
; RUN: llvm-as %t/version-only.ll -o %t/version-only.bc
; RUN: not llvm-lto2 run %t/version-only.bc -r %t/version-only.bc,f,px -o %t/out 2>&1 | FileCheck %s --check-prefix=TRIPLE
; RUN: llvm-cat -b %t/ordinary.bc %t/wrong.bc -o %t/concat.bc
; RUN: not llvm-lto2 run %t/concat.bc -r %t/concat.bc,g,px -r %t/concat.bc,f,px -o %t/out 2>&1 | FileCheck %s --check-prefix=TRIPLE
; RUN: llvm-as %t/no-identity.ll -o %t/no-identity.bc
; RUN: not llvm-lto2 run %t/no-identity.bc -r %t/no-identity.bc,f,px -o %t/out 2>&1 | FileCheck %s --check-prefix=IDENTITY
; IDENTITY: IA-16 bitcode requires ia16-abi-version 0.5
;--- ordinary.ll
target triple = "x86_64-unknown-linux-gnu"
target datalayout = "e-p:64:64"
define void @g() { ret void }
;--- version-only.ll
target triple = "x86_64-unknown-linux-gnu"
target datalayout = "e-p:64:64"
define void @f() { ret void }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-abi-version", i32 1536}
;--- no-identity.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-p:16:16"
define void @f() { ret void }
;--- wrong-triple.ll
target triple = "i386-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
;--- body.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
define internal ptr addrspace(2) @unused() addrspace(5) {
  %p = addrspacecast ptr addrspace(5) @f to ptr addrspace(2)
  ret ptr addrspace(2) %p
}

;--- object.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
define internal void @unused() addrspace(5) {
 %p = alloca [32768 x i8], align 2, addrspace(3)
 ret void
}
