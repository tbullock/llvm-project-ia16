; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i8088 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80186 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80188 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80286 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80286 -mattr=+protected-mode -O0 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80286 -mattr=+protected-mode -O2 -verify-machineinstrs -filetype=obj < %s -o %t.o
; RUN: llvm-objdump --triple=ia16 -dr %t.o | FileCheck %s --check-prefix=OBJECT --implicit-check-not=abort

; RUN: llc -mtriple=ia16 -mcpu=i8086 -verify-machineinstrs -filetype=obj < %s -o %t.o
; RUN: llvm-objdump --triple=ia16 -dr %t.o | FileCheck %s --check-prefix=OBJECT --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i8088 -verify-machineinstrs -filetype=obj < %s -o %t.o
; RUN: llvm-objdump --triple=ia16 -dr %t.o | FileCheck %s --check-prefix=OBJECT --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80186 -verify-machineinstrs -filetype=obj < %s -o %t.o
; RUN: llvm-objdump --triple=ia16 -dr %t.o | FileCheck %s --check-prefix=OBJECT --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80188 -verify-machineinstrs -filetype=obj < %s -o %t.o
; RUN: llvm-objdump --triple=ia16 -dr %t.o | FileCheck %s --check-prefix=OBJECT --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80286 -verify-machineinstrs -filetype=obj < %s -o %t.o
; RUN: llvm-objdump --triple=ia16 -dr %t.o | FileCheck %s --check-prefix=OBJECT --implicit-check-not=abort
; RUN: llc -mtriple=ia16 -mcpu=i80286 -mattr=+protected-mode -O0 -verify-machineinstrs -filetype=obj < %s -o %t.o
; RUN: llvm-objdump --triple=ia16 -dr %t.o | FileCheck %s --check-prefix=OBJECT --implicit-check-not=abort

; INT3 resumes at the following instruction and retains the function's return
; convention. It must also preserve the chain between observable memory writes.
declare void @llvm.debugtrap()

define void @break_near() addrspace(4) {
; CHECK-LABEL: break_near:
; CHECK: int3
; CHECK-NEXT: retw
; OBJECT-LABEL: <break_near>:
; OBJECT: cc {{.*}}int3
; OBJECT-NEXT: {{.*}}c3 {{.*}}retw
  call void @llvm.debugtrap()
  ret void
}

define void @break_far() addrspace(5) {
; CHECK-LABEL: break_far:
; CHECK: int3
; CHECK-NEXT: lretw
; OBJECT-LABEL: <break_far>:
; OBJECT: cc {{.*}}int3
; OBJECT-NEXT: {{.*}}cb {{.*}}lretw
  call void @llvm.debugtrap()
  ret void
}

define void @ordered(ptr %p) addrspace(4) {
; CHECK-LABEL: ordered:
; CHECK: movw $1,
; CHECK: int3
; CHECK: movw $2,
; CHECK: retw
  store volatile i16 1, ptr %p
  call void @llvm.debugtrap()
  store volatile i16 2, ptr %p
  ret void
}
