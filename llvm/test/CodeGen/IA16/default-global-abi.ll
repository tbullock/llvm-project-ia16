; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc %t/compact.ll -verify-machineinstrs -o %t/compact.s
; RUN: llc %t/compact.ll -target-abi=compact -verify-machineinstrs -o %t/explicit.s
; RUN: not llc %t/compact.ll -target-abi=large -o /dev/null 2>&1 | FileCheck %s --check-prefix=CONFLICT
; RUN: not llc %t/legacy-far.ll -target-abi=compact -o /dev/null 2>&1 | FileCheck %s --check-prefix=LAYOUT
; RUN: not llc %t/unidentified-far.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LAYOUT
; RUN: llc %t/near.ll -verify-machineinstrs -o %t/near.s
; RUN: not llc %t/legacy-huge.ll -target-abi=small -o /dev/null 2>&1 | FileCheck %s --check-prefix=LEGACY
; RUN: not llvm-link %t/compact.ll %t/large.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=MIXED
; CONFLICT: IA-16 target-abi option differs from module flag
; LAYOUT: IA-16 input data layout does not match its memory-model ABI
; MIXED: linking module flags 'target-abi': IDs have conflicting values
; LEGACY: legacy or conflicting IA-16 far-data ABI requires IR re-emission
;--- compact.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@value = addrspace(1) global i16 7, align 2
define i16 @read() addrspace(4) {
  %v = load i16, ptr addrspace(1) @value, align 2
  ret i16 %v
}
!llvm.module.flags = !{!0, !99}
!0 = !{i32 1, !"target-abi", !"compact"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- large.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P5-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @far_read() addrspace(5) { ret i16 9 }
!llvm.module.flags = !{!0, !99}
!0 = !{i32 1, !"target-abi", !"large"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- legacy-far.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16"
define i16 @legacy() addrspace(4) { ret i16 0 }
;--- unidentified-far.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16"
define i16 @unidentified() addrspace(4) { ret i16 0 }
;--- near.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @near() addrspace(4) { ret i16 0 }
;--- legacy-huge.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @legacy_huge() addrspace(5) { ret i16 0 }
!llvm.module.flags = !{!0, !99}
!0 = !{i32 1, !"ia16-memory-model", !"huge"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
