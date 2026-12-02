; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -target-abi=medium -verify-machineinstrs < %s | FileCheck %s
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P5-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @get_ds() addrspace(5) {
; CHECK-LABEL: get_ds:
; CHECK: movw %ds, %ax
; CHECK: lretw
  %ds = call i16 asm "movw %ds, $0", "=r"() #0
  ret i16 %ds
}
attributes #0 = { nounwind }
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"medium"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
