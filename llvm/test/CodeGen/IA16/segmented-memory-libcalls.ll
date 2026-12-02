; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=NEAR
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=large -mcpu=i8086 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=FAR
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
declare void @llvm.memcpy.p1.p2.i32(ptr addrspace(1), ptr addrspace(2), i32, i1 immarg)
declare void @llvm.memmove.p2.p0.i32(ptr addrspace(2), ptr, i32, i1 immarg)
declare void @llvm.memset.p1.i32(ptr addrspace(1), i8, i32, i1 immarg)

; Each copy passes two segmented pointers and both count words (12 bytes).
; The fill passes one segmented pointer, int16, and size_t32 (10 bytes).
; NEAR-LABEL: mixed_copy:
; NEAR: callw __ia16_memcpy_huge
; NEAR: addw $12, %sp
; FAR-LABEL: mixed_copy:
; FAR: .byte 154
; FAR: .reloc {{.*}}, R_386_16, __ia16_memcpy_huge
; FAR: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
; FAR: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
; FAR: addw $12, %sp
define void @mixed_copy(ptr addrspace(1) %dst, ptr addrspace(2) %src, i32 %n) {
  call void @llvm.memcpy.p1.p2.i32(ptr addrspace(1) %dst, ptr addrspace(2) %src, i32 %n, i1 true)
  ret void
}

; NEAR-LABEL: mixed_move:
; NEAR: movw %ds,
; NEAR: callw __ia16_memmove_huge
; NEAR: addw $12, %sp
; FAR-LABEL: mixed_move:
; FAR: .byte 154
; FAR: .reloc {{.*}}, R_386_16, __ia16_memmove_huge
define void @mixed_move(ptr addrspace(2) %dst, ptr %src, i32 %n) {
  call void @llvm.memmove.p2.p0.i32(ptr addrspace(2) %dst, ptr %src, i32 %n, i1 false)
  ret void
}

; NEAR-LABEL: far_fill:
; NEAR: callw __ia16_memset_huge
; NEAR: addw $10, %sp
; FAR-LABEL: far_fill:
; FAR: .byte 154
; FAR: .reloc {{.*}}, R_386_16, __ia16_memset_huge
define void @far_fill(ptr addrspace(1) %dst, i32 %n) {
  call void @llvm.memset.p1.i32(ptr addrspace(1) %dst, i8 123, i32 %n, i1 false)
  ret void
}
