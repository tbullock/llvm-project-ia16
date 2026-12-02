; REQUIRES: ia16-registered-target
; RUN: llc %s -verify-machineinstrs -o - | FileCheck %s
; RUN: llc %s -verify-machineinstrs -filetype=obj -o %t.o
; RUN: llvm-readobj -r %t.o | FileCheck %s --check-prefix=RELOC
; Mode derives from the module ABI even when function features omit it.
; Different tuning entries must retain the protected interrupt convention.
target triple = "ia16-unknown-none-elf"
; CHECK-LABEL: handler:
; CHECK: pushw %ax
; CHECK-NEXT: pushw %ds
; CHECK: movw {{.*}}, %ax
; CHECK-NEXT: movw %ax, %ds
; CHECK: popw %ds
; CHECK-NEXT: popw %ax
; CHECK-NEXT: iretw
; CHECK-LABEL: handler_again:
; CHECK: pushw %ax
; CHECK-NEXT: pushw %ds
; CHECK: movw {{.*}}, %ax
; CHECK-NEXT: movw %ax, %ds
; CHECK: popw %ds
; CHECK-NEXT: popw %ax
; CHECK-NEXT: iretw
; RELOC-COUNT-2: R_386_SEL16 __ia16_data_base
define void @handler() #0 { ret void }
define void @handler_again() #1 { ret void }
attributes #0 = { "ia16-interrupt" "target-cpu"="i80286" "tune-cpu"="i8086" }
attributes #1 = { "ia16-interrupt" "target-cpu"="i286" "tune-cpu"="i80188" "target-features"="+protected-mode" }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
