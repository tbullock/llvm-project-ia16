// REQUIRES: ia16-registered-target
// RUN: split-file %s %t
// RUN: llvm-as %t/good.ll -o %t/good.bc
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -mlink-bitcode-file %t/good.bc -emit-llvm -O2 %t/main.c -o - | FileCheck %s --check-prefix=GOOD
// GOOD: ret i16 7
// RUN: llvm-as %t/bad.ll -o %t/bad.bc
// RUN: not %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -mlink-bitcode-file %t/bad.bc -emit-llvm -O2 %t/main.c -o /dev/null 2>&1 | FileCheck %s --check-prefix=BAD
// BAD: IA-16 protected huge requires an IA16 input triple
// RUN: llvm-as %t/old.ll -o %t/old.bc
// RUN: not %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -mlink-bitcode-file %t/old.bc -emit-llvm -O2 %t/main.c -o /dev/null 2>&1 | FileCheck %s --check-prefix=OLD
// OLD: protected huge bitcode linking requires ABI 0.6 on every input
//--- main.c
int ext(void);
int test(void) { return ext(); }
//--- good.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @ext() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
//--- bad.ll
target triple = "i386-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @ext() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
//--- old.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @ext() addrspace(5) { ret i16 7 }
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
