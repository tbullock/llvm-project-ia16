; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=OPT
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i80286 -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=OPT
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O0 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=O0

; OPT-LABEL: increment_far:
; OPT: pushw %es
; OPT-NEXT: movw {{.*}}, %es
; OPT-NEXT: movw %es:
; OPT-NOT: popw %es
; OPT-NOT: pushw %es
; OPT: movw {{.*}}, %es:
; OPT-NEXT: popw %es
; OPT-NOT: pushw %es
; OPT: retw
; O0-LABEL: increment_far:
; O0: pushw %es
; O0: popw %es
; O0: pushw %es
; O0: popw %es
; O0: retw
define void @increment_far(ptr addrspace(1) %p) {
  %v = load i16, ptr addrspace(1) %p, align 1
  %sum = add i16 %v, 7
  store i16 %sum, ptr addrspace(1) %p, align 1
  ret void
}
