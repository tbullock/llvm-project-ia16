; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s
; Explicit AS0 allocas retain the legacy stack-shape combine control.
; A conditional load may choose between SS-relative locals. Narrowing their
; far addresses must preserve SS after the address moves into a general reg.
define i16 @selected_stack_load(i1 %which) {
entry:
  %a = alloca i16, align 2, addrspace(0)
  %b = alloca i16, align 2, addrspace(0)
  %af = addrspacecast ptr %a to ptr addrspace(1)
  %bf = addrspacecast ptr %b to ptr addrspace(1)
  call void @fill(ptr addrspace(1) %af, ptr addrspace(1) %bf)
  %av = load i16, ptr addrspace(1) %af, align 2
  %bv = load i16, ptr addrspace(1) %bf, align 2
  %value = select i1 %which, i16 %av, i16 %bv
  ret i16 %value
}
declare void @fill(ptr addrspace(1), ptr addrspace(1))
; CHECK-LABEL: selected_stack_load:
; CHECK: movw %ss:(%
