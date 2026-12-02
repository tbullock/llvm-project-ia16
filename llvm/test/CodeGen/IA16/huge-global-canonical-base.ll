; REQUIRES: ia16-registered-target
; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -O0 -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=BASE
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -O2 -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=BASE
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=tiny -mcpu=i8086 -O0 -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=TINY
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -O0 -filetype=obj -o %t.o %s
; RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=RELOC
; Bare IR is literal current IA-16 contract, permitting small/tiny controls.
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@blob = addrspace(2) global [196610 x i8] zeroinitializer, align 1
; BASE-LABEL: base:
; BASE-NOT: shlw
; BASE-NOT: shrw
; BASE-NOT: andw
; BASE: retw
; TINY-LABEL: base:
; TINY: andw
; TINY: retw
; RELOC: R_386_HUGE8 blob
; RELOC: R_386_SEG16 blob
define ptr addrspace(2) @base() { ret ptr addrspace(2) @blob }
; A nonzero/full-width displacement must retain the real normalization path.
define ptr addrspace(2) @paragraph() {
  %p = getelementptr [196610 x i8], ptr addrspace(2) @blob, i32 0, i32 17
  ret ptr addrspace(2) %p
}
define ptr addrspace(2) @wide() {
  %p = getelementptr [196610 x i8], ptr addrspace(2) @blob, i32 0, i32 131073
  ret ptr addrspace(2) %p
}
define ptr addrspace(2) @dynamic(i32 %n) {
  %p = getelementptr [196610 x i8], ptr addrspace(2) @blob, i32 0, i32 %n
  ret ptr addrspace(2) %p
}
