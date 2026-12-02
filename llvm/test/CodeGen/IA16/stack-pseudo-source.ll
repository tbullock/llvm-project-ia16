; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i80286 -code-model=small -O2 -verify-machineinstrs -stop-after=finalize-isel %s -o - | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i80286 -code-model=large -O2 -verify-machineinstrs -stop-after=finalize-isel %s -o - | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i80286 -code-model=large -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=ASM
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O2 -verify-machineinstrs %S/selected-stack-load.ll -o - | FileCheck %S/selected-stack-load.ll
;
; Narrowing stack-backed AS1 to FI/FI+constant retains the memory operand's AS3.
; Alignment1 understates the FI's alignment2, provoking store refinement.
target triple = "ia16-pc-dos-elf"
declare void @escape(ptr addrspace(1))

define i16 @fixed_stack_refine(i16 %value) {
; MIR-LABEL: name: fixed_stack_refine
; MIR: (store (s16){{.*}}addrspace 3)
; MIR: (volatile{{.*}} load (s16){{.*}}addrspace 3)
entry:
  %slot = alloca [2 x i16], align 2, addrspace(3)
  %far = addrspacecast ptr addrspace(3) %slot to ptr addrspace(1)
  call void @escape(ptr addrspace(1) %far)
  store i16 %value, ptr addrspace(1) %far, align 1
  %v = load volatile i16, ptr addrspace(1) %far, align 2
  ret i16 %v
}

define i16 @fixed_stack_offset_refine(i16 %value) {
; MIR-LABEL: name: fixed_stack_offset_refine
; MIR: (store (s16){{.*}}addrspace 3)
; MIR: (volatile{{.*}} load (s16){{.*}}addrspace 3)
entry:
  %slot = alloca [2 x i16], align 2, addrspace(3)
  %offset = getelementptr [2 x i16], ptr addrspace(3) %slot, i16 0, i16 1
  %far = addrspacecast ptr addrspace(3) %offset to ptr addrspace(1)
  call void @escape(ptr addrspace(1) %far)
  store i16 %value, ptr addrspace(1) %far, align 1
  %v = load volatile i16, ptr addrspace(1) %far, align 2
  ret i16 %v
}

; Preserve SS when a selected stack address is held in a non-BP register.
define i16 @selected_stack_refine(i1 %which) {
; ASM-LABEL: selected_stack_refine:
; ASM: movw %ss:(%
entry:
  %a = alloca i16, align 2, addrspace(3)
  %b = alloca i16, align 2, addrspace(3)
  %af = addrspacecast ptr addrspace(3) %a to ptr addrspace(1)
  %bf = addrspacecast ptr addrspace(3) %b to ptr addrspace(1)
  call void @escape(ptr addrspace(1) %af)
  call void @escape(ptr addrspace(1) %bf)
  %av = load i16, ptr addrspace(1) %af, align 1
  %bv = load i16, ptr addrspace(1) %bf, align 1
  %v = select i1 %which, i16 %av, i16 %bv
  ret i16 %v
}
