; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: not opt -passes=globaldce -disable-output %t/common.ll 2>&1 | FileCheck %s --check-prefix=COMMON
; RUN: not llc -O2 -o /dev/null %t/common.ll 2>&1 | FileCheck %s --check-prefix=COMMON
; COMMON: near COMMON storage
; RUN: not opt -passes=globaldce -disable-output %t/section.ll 2>&1 | FileCheck %s --check-prefix=SECTION
; RUN: not llc -O2 -o /dev/null %t/section.ll 2>&1 | FileCheck %s --check-prefix=SECTION
; SECTION: near storage requires
; RUN: not opt -passes=globaldce -disable-output %t/ss.ll 2>&1 | FileCheck %s --check-prefix=SS
; RUN: not llc -O2 -o /dev/null %t/ss.ll 2>&1 | FileCheck %s --check-prefix=SS
; SS: static SS storage
; RUN: not opt -passes=globaldce -disable-output %t/alias.ll 2>&1 | FileCheck %s --check-prefix=ALIAS
; RUN: not llc -O2 -o /dev/null %t/alias.ll 2>&1 | FileCheck %s --check-prefix=ALIAS
; ALIAS: near alias requires proven DS storage

; RUN: not opt -passes=globaldce -disable-output %t/far-bss.ll 2>&1 | FileCheck %s --check-prefix=FARBSS
; RUN: not llc -O2 -o /dev/null %t/far-bss.ll 2>&1 | FileCheck %s --check-prefix=FARBSS
; FARBSS: requires a zero initializer

; RUN: not opt -passes=globaldce -disable-output %t/protected-near.ll 2>&1 | FileCheck %s --check-prefix=PROTECTEDNEAR
; RUN: not llc -O2 -o /dev/null %t/protected-near.ll 2>&1 | FileCheck %s --check-prefix=PROTECTEDNEAR
; PROTECTEDNEAR: unsupported static selector construction

; RUN: not opt -passes=globaldce -disable-output %t/protected-default.ll 2>&1 | FileCheck %s --check-prefix=PROTECTEDDEFAULT
; RUN: not llc -O2 -o /dev/null %t/protected-default.ll 2>&1 | FileCheck %s --check-prefix=PROTECTEDDEFAULT
; PROTECTEDDEFAULT: requires a selector-bearing far section

; RUN: not opt -passes=globaldce -disable-output %t/placed-alias.ll 2>&1 | FileCheck %s --check-prefix=PLACEDALIAS
; RUN: not llc -O2 -o /dev/null %t/placed-alias.ll 2>&1 | FileCheck %s --check-prefix=PLACEDALIAS
; PLACEDALIAS: cross-address-space near aliases are unsupported

;--- common.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
@bad = common global i16 0

;--- section.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
@bad = internal global i16 1, section ".data"

;--- ss.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
@bad = internal addrspace(3) global i16 1

;--- alias.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
@far = addrspace(1) global i16 1
@bad = alias i16, addrspacecast (ptr addrspace(1) @far to ptr)

;--- far-bss.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
@bad = internal addrspace(1) global i16 1, section ".nearbss.extra"

;--- protected-near.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1, !2}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
@bad = internal addrspace(1) global i16 0, section ".neardata.extra"

;--- protected-default.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1, !2}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
@bad = internal addrspace(1) global i16 0

;--- placed-alias.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
@far = addrspace(1) global i16 1, section ".neardata"
@bad = alias i16, addrspacecast (ptr addrspace(1) @far to ptr)
