; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O0 -o - %s | FileCheck %s --check-prefix=REAL
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O2 -o - %s | FileCheck %s --check-prefix=REAL
; RUN: opt -O2 -S %s | llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O2 -o - | FileCheck %s --check-prefix=REAL
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -verify-machineinstrs -filetype=obj -o %t.o %s

target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

@node = global {ptr} {ptr @node}

define ptr @get_node() {
; REAL-LABEL: get_node:
; REAL: movw $node, %ax
  ret ptr @node
}

define ptr addrspace(2) @huge_advance(ptr addrspace(2) %p, i32 %n) {
; REAL-LABEL: huge_advance:
; REAL: andw
  %q = getelementptr i8, ptr addrspace(2) %p, i32 %n
  ret ptr addrspace(2) %q
}

define ptr addrspace(1) @far_advance(ptr addrspace(1) %p, i16 %n) {
; REAL-LABEL: far_advance:
; REAL-NOT: andw
  %q = getelementptr i8, ptr addrspace(1) %p, i16 %n
  ret ptr addrspace(1) %q
}

define ptr addrspace(2) @huge_constant() {
; REAL-LABEL: huge_constant:
; REAL: movw $0, %ax
; REAL: movw $4662, %dx
  ret ptr addrspace(2) getelementptr (i8, ptr addrspace(2) inttoptr (i32 305397775 to ptr addrspace(2)), i32 17)
}

define i32 @huge_nested_constant() {
; REAL-LABEL: huge_nested_constant:
; REAL: movw $0, %ax
; REAL: movw $4662, %dx
  ret i32 ptrtoint (ptr addrspace(2) getelementptr (i8, ptr addrspace(2) inttoptr (i32 305397775 to ptr addrspace(2)), i32 17) to i32)
}

define {ptr addrspace(2)} @huge_aggregate_constant() {
; REAL-LABEL: huge_aggregate_constant:
; REAL: movw $0, %ax
; REAL: movw $4662, %dx
  ret {ptr addrspace(2)} {ptr addrspace(2) getelementptr (i8, ptr addrspace(2) inttoptr (i32 305397775 to ptr addrspace(2)), i32 17)}
}

define ptr addrspace(2) @huge_phi(i1 %cond) {
entry:
  br i1 %cond, label %left, label %right
left:
  br label %join
right:
  br label %join
join:
  %p = phi ptr addrspace(2) [getelementptr (i8, ptr addrspace(2) inttoptr (i32 305397775 to ptr addrspace(2)), i32 17), %left], [null, %right]
  ret ptr addrspace(2) %p
}
