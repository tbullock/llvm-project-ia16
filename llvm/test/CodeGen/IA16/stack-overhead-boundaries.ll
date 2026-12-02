; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s --check-prefix=REAL
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -mattr=+protected-mode -O0 -verify-machineinstrs %t/protected-valid.ll -o - | FileCheck %s --check-prefix=PROTECTED
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/far-call.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LIMIT
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/far-access.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LIMIT
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/interrupt.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LIMIT
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -mattr=+protected-mode -O0 %t/protected-interrupt.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LIMIT
; LIMIT: IA-16 static stack extent exceeds 65535 bytes
; This checks representability, not actual available stack or interrupt capacity.
; Generic AX/ES save slots belong to StackSize; explicit BP/AX/DS and transient
; far-access ES pushes are additional. Protected test is a same-level gate
; without error code; privilege-change frames remain outside the contract.
;--- valid.ll
declare void @far_target() addrspace(5)
define void @far_call_limit() noinline optnone {
; REAL-LABEL: far_call_limit:
; REAL: subw $65526, %sp
; REAL: R_386_16, far_target
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32760 x i8], align 2
  store volatile i8 1, ptr %p
  call addrspace(5) void @far_target()
  ret void
}
define void @far_access_limit(ptr addrspace(1) %src) noinline optnone {
; REAL-LABEL: far_access_limit:
; REAL: subw $65524, %sp
; REAL: pushw %es
; REAL: popw %es
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32756 x i8], align 2
  %v = load volatile i8, ptr addrspace(1) %src
  store volatile i8 %v, ptr %p
  ret void
}
define void @interrupt_limit() noinline optnone "ia16-interrupt" {
; REAL-LABEL: interrupt_limit:
; REAL: subw $65526, %sp
; REAL: iretw
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32758 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- protected-valid.ll
define void @protected_limit() noinline optnone "ia16-interrupt" {
; PROTECTED-LABEL: protected_limit:
; PROTECTED: pushw %ax
; PROTECTED: pushw %ds
; PROTECTED: pushw %bp
; PROTECTED: subw $65522, %sp
; PROTECTED: popw %ds
; PROTECTED: popw %ax
; PROTECTED: iretw
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32756 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
;--- far-call.ll
declare void @far_target() addrspace(5)
define void @far_call_over() noinline optnone {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32762 x i8], align 2
  store volatile i8 1, ptr %p
  call addrspace(5) void @far_target()
  ret void
}
;--- far-access.ll
define void @far_access_over(ptr addrspace(1) %src) noinline optnone {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32758 x i8], align 2
  %v = load volatile i8, ptr addrspace(1) %src
  store volatile i8 %v, ptr %p
  ret void
}
;--- interrupt.ll
define void @interrupt_over() noinline optnone "ia16-interrupt" {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32760 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- protected-interrupt.ll
define void @protected_over() noinline optnone "ia16-interrupt" {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32758 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
