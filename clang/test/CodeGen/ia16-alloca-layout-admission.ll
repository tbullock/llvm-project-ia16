; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -x ir -c %t/current-near.ll -o %t/clang-near.o
; RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -x ir -c %t/current-far.ll -o %t/clang-far.o
; RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -x ir -c %t/old-near.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -x ir -c %t/old-far.ll -o /dev/null 2>&1 | FileCheck %s
; CHECK: IA-16 input data layout does not match its memory-model ABI
;--- current-near.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- current-far.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- old-near.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- old-far.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16"
define i16 @entry() addrspace(4) { ret i16 7 }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
