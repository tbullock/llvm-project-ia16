; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llvm-as %t/early.ll -o %t/early.bc
; RUN: llvm-as %t/late.ll -o %t/late.bc
; RUN: llvm-link %t/early.bc %t/late.bc -o %t/mixed.bc
; RUN: llc %t/mixed.bc -mcpu=i8086 -verify-machineinstrs -filetype=obj -o %t/mixed.o
; RUN: llvm-objdump -d --triple=ia16 --mcpu=i80286 %t/mixed.o | FileCheck %s
; RUN: llvm-lto2 run %t/early.bc %t/late.bc -o %t/full -save-temps -r %t/early.bc,early,px -r %t/early.bc,early_again,px -r %t/late.bc,late,px -r %t/late.bc,late_again,px -r %t/early.bc,early_188,px -r %t/late.bc,late_186,px -r %t/late.bc,late_188,px
; RUN: llvm-dis %t/full.0.4.opt.bc -o - | FileCheck %s --check-prefix=ATTR
; RUN: llvm-objdump -d --triple=ia16 --mcpu=i80286 %t/full.0 | FileCheck %s
; RUN: opt -module-summary %t/early.bc -o %t/early-thin.bc
; RUN: opt -module-summary %t/late.bc -o %t/late-thin.bc
; RUN: llvm-lto2 run %t/early-thin.bc %t/late-thin.bc -o %t/thin -save-temps -r %t/early-thin.bc,early,px -r %t/early-thin.bc,early_again,px -r %t/late-thin.bc,late,px -r %t/late-thin.bc,late_again,px -r %t/early-thin.bc,early_188,px -r %t/late-thin.bc,late_186,px -r %t/late-thin.bc,late_188,px
; RUN: llvm-dis %t/thin.1.4.opt.bc -o - | FileCheck %s --check-prefix=ATTR-EARLY
; RUN: llvm-dis %t/thin.2.4.opt.bc -o - | FileCheck %s --check-prefix=ATTR-LATE
; RUN: llvm-objdump -d --triple=ia16 --mcpu=i80286 %t/thin.1 | FileCheck %s --check-prefix=EARLY
; RUN: llvm-objdump -d --triple=ia16 --mcpu=i80286 %t/thin.2 | FileCheck %s --check-prefix=LATE
;
; Tuning to a newer CPU cannot enable immediate shifts on an 8086, and tuning
; to an older CPU must not remove architectural 186 instructions. Different
; tuning choices coexist without contaminating subsequent functions.
; ATTR-DAG: "target-cpu"="i8086" "tune-cpu"="i80286"
; ATTR-DAG: "target-cpu"="i8086" "tune-cpu"="i8088"
; ATTR-DAG: "target-cpu"="i8086" "tune-cpu"="i80188"
; ATTR-DAG: "target-cpu"="i80186" "tune-cpu"="i8086"
; ATTR-DAG: "target-cpu"="i80286" "tune-cpu"="i8088"
; ATTR-DAG: "target-cpu"="i80186" "tune-cpu"="i80188"
; ATTR-DAG: "target-cpu"="i80188" "tune-cpu"="i80186"
; ATTR-EARLY-DAG: "target-cpu"="i8086" "tune-cpu"="i80286"
; ATTR-EARLY-DAG: "target-cpu"="i8086" "tune-cpu"="i8088"
; ATTR-EARLY-DAG: "target-cpu"="i8086" "tune-cpu"="i80188"
; ATTR-LATE-DAG: "target-cpu"="i80186" "tune-cpu"="i8086"
; ATTR-LATE-DAG: "target-cpu"="i80286" "tune-cpu"="i8088"
; ATTR-LATE-DAG: "target-cpu"="i80186" "tune-cpu"="i80188"
; ATTR-LATE-DAG: "target-cpu"="i80188" "tune-cpu"="i80186"
; CHECK-LABEL: <early>:
; CHECK-NOT: shlw $
; CHECK: shlw %ax
; CHECK-NEXT: {{.*}}shlw %ax
; CHECK-NEXT: {{.*}}shlw %ax
; CHECK: retw
; CHECK-LABEL: <early_again>:
; CHECK-NOT: shlw $
; CHECK: shlw %ax
; CHECK-NEXT: {{.*}}shlw %ax
; CHECK-NEXT: {{.*}}shlw %ax
; CHECK: retw
; CHECK-LABEL: <early_188>:
; CHECK-NOT: shlw $
; CHECK: shlw %ax
; CHECK-NEXT: {{.*}}shlw %ax
; CHECK-NEXT: {{.*}}shlw %ax
; CHECK: retw
; CHECK-LABEL: <late>:
; CHECK: shlw $0x3, %ax
; CHECK: retw
; CHECK-LABEL: <late_again>:
; CHECK: shlw $0x3, %ax
; CHECK: retw
; CHECK-LABEL: <late_186>:
; CHECK: shlw $0x3, %ax
; CHECK: retw
; CHECK-LABEL: <late_188>:
; CHECK: shlw $0x3, %ax
; CHECK: retw
; EARLY-LABEL: <early>:
; EARLY-NOT: shlw $
; EARLY: shlw %ax
; EARLY-NEXT: {{.*}}shlw %ax
; EARLY-NEXT: {{.*}}shlw %ax
; EARLY: retw
; EARLY-LABEL: <early_again>:
; EARLY-NOT: shlw $
; EARLY: shlw %ax
; EARLY-NEXT: {{.*}}shlw %ax
; EARLY-NEXT: {{.*}}shlw %ax
; EARLY: retw
; EARLY-LABEL: <early_188>:
; EARLY-NOT: shlw $
; EARLY: shlw %ax
; EARLY-NEXT: {{.*}}shlw %ax
; EARLY-NEXT: {{.*}}shlw %ax
; EARLY: retw
; LATE-LABEL: <late>:
; LATE: shlw $0x3, %ax
; LATE: retw
; LATE-LABEL: <late_again>:
; LATE: shlw $0x3, %ax
; LATE: retw
; LATE-LABEL: <late_186>:
; LATE: shlw $0x3, %ax
; LATE: retw
; LATE-LABEL: <late_188>:
; LATE: shlw $0x3, %ax
; LATE: retw

;--- early.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @early(i16 %v) #0 {
  %r = shl i16 %v, 3
  ret i16 %r
}
define i16 @early_again(i16 %v) #1 {
  %r = shl i16 %v, 3
  ret i16 %r
}
define i16 @early_188(i16 %v) #2 {
  %r = shl i16 %v, 3
  ret i16 %r
}
attributes #2 = { noinline "target-cpu"="i8086" "tune-cpu"="i80188" }
attributes #0 = { noinline "target-cpu"="i8086" "tune-cpu"="i80286" }
attributes #1 = { noinline "target-cpu"="i8086" "tune-cpu"="i8088" }
!llvm.module.flags = !{!0, !1, !2}
!0 = !{i32 1, !"ia16-protected-mode", i32 0}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
!2 = !{i32 1, !"target-abi", !"small"}
;--- late.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @late(i16 %v) #0 {
  %r = shl i16 %v, 3
  ret i16 %r
}
define i16 @late_again(i16 %v) #1 {
  %r = shl i16 %v, 3
  ret i16 %r
}
define i16 @late_186(i16 %v) #2 {
  %r = shl i16 %v, 3
  ret i16 %r
}
define i16 @late_188(i16 %v) #3 {
  %r = shl i16 %v, 3
  ret i16 %r
}
attributes #2 = { noinline "target-cpu"="i80186" "tune-cpu"="i80188" }
attributes #3 = { noinline "target-cpu"="i80188" "tune-cpu"="i80186" }
attributes #0 = { noinline "target-cpu"="i80186" "tune-cpu"="i8086" }
attributes #1 = { noinline "target-cpu"="i80286" "tune-cpu"="i8088" }
!llvm.module.flags = !{!0, !1, !2}
!0 = !{i32 1, !"ia16-protected-mode", i32 0}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
!2 = !{i32 1, !"target-abi", !"small"}
