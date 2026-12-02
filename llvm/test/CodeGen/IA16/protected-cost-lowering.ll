; REQUIRES: ia16-registered-target
; RUN: llc -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -verify-machineinstrs -filetype=obj %s -o %t.o
; The module execution ABI is protected throughout, with independent tuning.
target triple = "ia16-unknown-none-elf"
declare void @far() addrspace(5)
define i16 @protected(ptr addrspace(1) %p) #0 {
; CHECK-LABEL: protected:
; CHECK: pushw %es
; CHECK-NEXT: movw {{.*}}, %es
; CHECK-NEXT: movw %es:
; CHECK-NEXT: popw %es
; CHECK: .byte 154
; CHECK: R_386_OFF16, far
; CHECK: R_386_SEL16, far
  %v = load i16, ptr addrspace(1) %p, align 2
  call addrspace(5) void @far()
  ret i16 %v
}
define void @far_return() addrspace(5) #0 {
; CHECK-LABEL: far_return:
; CHECK: lretw
  ret void
}
define void @interrupt_return() #1 {
; CHECK-LABEL: interrupt_return:
; CHECK: pushw %ax
; CHECK-NEXT: pushw %ds
; CHECK: cld
; CHECK: movw {{.*}}, %ax
; CHECK-NEXT: movw %ax, %ds
; CHECK: popw %ds
; CHECK-NEXT: popw %ax
; CHECK-NEXT: iretw
  ret void
}
attributes #0 = { "target-cpu"="i80286" "tune-cpu"="i286" }
attributes #1 = { "ia16-interrupt" "target-cpu"="i80286" "tune-cpu"="i80286" }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
