; Huge normalization with raw encodings and full-width signed offsets.
; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -O0 -verify-machineinstrs -o %t %s
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i80186 -O2 -verify-machineinstrs -o %t %s
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i80286 -O2 -verify-machineinstrs -o %t %s
; Pair this legal-backend coverage with linked native normalization-runtime.c.
; Raw/negative GEP deliberately has no inbounds/no-wrap assumptions.
target triple = "ia16-pc-dos-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define ptr addrspace(2) @construct(i32 %raw) {
  %p = inttoptr i32 %raw to ptr addrspace(2)
  ret ptr addrspace(2) %p
}
define ptr addrspace(2) @advance(ptr addrspace(2) %base, i32 %delta) {
  %p = getelementptr i8, ptr addrspace(2) %base, i32 %delta
  ret ptr addrspace(2) %p
}
define ptr addrspace(2) @backward(ptr addrspace(2) %base) {
  %p = getelementptr i8, ptr addrspace(2) %base, i32 -65537
  ret ptr addrspace(2) %p
}
define ptr addrspace(2) @scaled(ptr addrspace(2) %base, i32 %delta) {
  %p = getelementptr i32, ptr addrspace(2) %base, i32 %delta
  ret ptr addrspace(2) %p
}
