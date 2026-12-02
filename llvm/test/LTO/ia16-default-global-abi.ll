; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llvm-as %t/compact.ll -o %t/compact.bc
; RUN: llvm-lto2 run %t/compact.bc -r %t/compact.bc,read,px -r %t/compact.bc,value,px -o %t/full
; RUN: opt -module-summary %t/compact.ll -o %t/thin.bc
; RUN: llvm-lto2 run %t/thin.bc -r %t/thin.bc,read,px -r %t/thin.bc,value,px -o %t/thin
; RUN: llvm-lto -save-merged-module -exported-symbol=read -exported-symbol=value %t/compact.bc -o %t/legacy-full
; RUN: llvm-lto -list-symbols-only %t/compact.bc | FileCheck %s --check-prefix=SYMBOLS
; RUN: llvm-dis %t/legacy-full.merged.bc -o - | FileCheck %s --check-prefix=MERGED
; RUN: not llvm-lto -target-abi=large -exported-symbol=read %t/compact.bc -o %t/legacy-bad 2>&1 | FileCheck %s --check-prefix=OLD-CONFLICT
; RUN: not --crash llvm-lto -thinlto-action=run %t/thin.bc 2>&1 | FileCheck %s --check-prefix=OLD-THIN
; RUN: not --crash llvm-lto -thinlto-action=optimize %t/thin.bc -o %t/unsupported-opt.bc 2>&1 | FileCheck %s --check-prefix=OLD-THIN
; RUN: not --crash llvm-lto -thinlto-action=codegen %t/thin.bc -o %t/unsupported.o 2>&1 | FileCheck %s --check-prefix=OLD-THIN
; RUN: not --crash llvm-lto2 run %t/compact.bc -target-abi=large -r %t/compact.bc,read,px -r %t/compact.bc,value,px -o %t/bad 2>&1 | FileCheck %s --check-prefix=CONFLICT
; RUN: llvm-as %t/legacy.ll -o %t/legacy.bc
; RUN: not --crash llvm-lto2 run %t/legacy.bc -r %t/legacy.bc,legacy,px -o %t/old 2>&1 | FileCheck %s --check-prefix=LEGACY
; RUN: llvm-as %t/legacy-huge.ll -o %t/legacy-huge.bc
; RUN: not --crash llvm-lto2 run %t/legacy-huge.bc -target-abi=small -r %t/legacy-huge.bc,legacy_huge,px -o %t/conflict-legacy 2>&1 | FileCheck %s --check-prefix=LEGACY
; RUN: not llvm-lto -target-abi=small -exported-symbol=legacy_huge %t/legacy-huge.bc -o %t/old-conflict 2>&1 | FileCheck %s --check-prefix=LEGACY
; RUN: opt -module-summary %t/legacy-medium.ll -o %t/legacy-medium.bc
; RUN: llvm-lto -thinlto-action=codegen %t/legacy-medium.bc -o %t/legacy-medium.o
; RUN: llvm-readobj --relocations %t/legacy-medium.o | FileCheck %s --check-prefix=MEDIUM
; RUN: opt -module-summary %t/legacy-tiny.ll -o %t/legacy-tiny.bc
; RUN: llvm-lto -thinlto-action=codegen %t/legacy-tiny.bc -o %t/legacy-tiny.o
; RUN: llvm-readobj --relocations %t/legacy-tiny.o | FileCheck %s --check-prefix=TINY
; CONFLICT: IA-16 LTO target-abi option differs from module flag
; LEGACY: legacy or conflicting IA-16 far-data ABI requires IR re-emission
; MERGED: target datalayout = "e-m:e-P4-G1-p:16:16-{{.*}}-S16-A3"
; MERGED: !{{[0-9]+}} = !{i32 1, !"target-abi", !"compact"}
; OLD-CONFLICT: IA-16 legacy LTO target-abi option differs from module flag
; OLD-THIN: legacy ThinLTO IA-16 far-data input is unsupported; use llvm-lto2
; SYMBOLS-DAG: read
; SYMBOLS-DAG: value
; MEDIUM: R_386_16 __ia16_memcpy_huge
; MEDIUM: R_386_SEG16 __ia16_code_base
; TINY-NOT: R_386_SEG16
; TINY: R_386_16 far_data
; TINY-NOT: R_386_SEG16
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
;--- legacy.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @legacy() addrspace(4) { ret i16 0 }
!llvm.module.flags = !{!0, !99}
!0 = !{i32 1, !"ia16-memory-model", !"compact"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- legacy-huge.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @legacy_huge() addrspace(5) { ret i16 0 }
!llvm.module.flags = !{!0, !99}
!0 = !{i32 1, !"ia16-memory-model", !"huge"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- legacy-medium.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
declare void @llvm.memcpy.p1.p2.i32(ptr addrspace(1), ptr addrspace(2), i32, i1 immarg)
define void @mixed_copy(ptr addrspace(1) %dst, ptr addrspace(2) %src, i32 %n) addrspace(5) {
 call void @llvm.memcpy.p1.p2.i32(ptr addrspace(1) %dst, ptr addrspace(2) %src, i32 %n, i1 true)
 ret void
}
!llvm.module.flags = !{!0, !1, !99}
!0 = !{i32 1, !"Code Model", i32 3}
!1 = !{i32 1, !"ia16-memory-model", !"medium"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
;--- legacy-tiny.ll
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@far_data = external addrspace(1) global i16
define ptr addrspace(1) @tiny_address() addrspace(4) {
 ret ptr addrspace(1) @far_data
}
!llvm.module.flags = !{!0, !1, !99}
!0 = !{i32 1, !"Code Model", i32 0}
!1 = !{i32 1, !"ia16-memory-model", !"tiny"}
!99 = !{i32 1, !"ia16-abi-version", i32 1280}
