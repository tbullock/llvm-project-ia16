; REQUIRES: ia16-registered-target
; RUN: opt -mcpu=i80286 -passes='default<O2>' -S %s -o %t.ll
; RUN: llc -mcpu=i80286 -filetype=obj %s -o %t.o
; RUN: llc -mcpu=i80286 -filetype=obj %t.ll -o %t.opt.o
; RUN: llvm-readobj --relocations %t.o | FileCheck %s
; CHECK-DAG: R_386_PHUGE_ABI
; CHECK-DAG: R_386_PHUGE32 arena
; CHECK-DAG: R_386_PHUGE32 near_word
; CHECK-DAG: R_386_PFAR32 inside
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
@arena = addrspace(2) global [131104 x i8] zeroinitializer, align 2
@near_word = global i16 3, section ".neardata", align 2
@inside = addrspace(2) global ptr addrspace(2) getelementptr ([131104 x i8], ptr addrspace(2) @arena, i32 0, i32 65535), align 2
@end = addrspace(2) global ptr addrspace(2) getelementptr ([131104 x i8], ptr addrspace(2) @arena, i32 0, i32 131104), align 2
@near_as_huge = addrspace(2) global ptr addrspace(2) addrspacecast (ptr @near_word to ptr addrspace(2)), align 2
@huge_as_far = addrspace(2) global ptr addrspace(1) addrspacecast (ptr addrspace(2) @inside to ptr addrspace(1)), align 2

define ptr addrspace(2) @offset(ptr addrspace(2) %base, i32 %index) addrspace(5) {
  %p = getelementptr i8, ptr addrspace(2) %base, i32 %index
  ret ptr addrspace(2) %p
}

define i32 @distance(ptr addrspace(2) %a, ptr addrspace(2) %b) addrspace(5) {
  %ai = ptrtoint ptr addrspace(2) %a to i32
  %bi = ptrtoint ptr addrspace(2) %b to i32
  %distance = sub i32 %ai, %bi
  ret i32 %distance
}

define i16 @alias(ptr %near, ptr addrspace(3) %stack,
                  ptr addrspace(1) %far) addrspace(5) {
  %nh = addrspacecast ptr %near to ptr addrspace(2)
  %sh = addrspacecast ptr addrspace(3) %stack to ptr addrspace(2)
  %fh = addrspacecast ptr addrspace(1) %far to ptr addrspace(2)
  store i16 7, ptr addrspace(2) %nh, align 2
  store i16 11, ptr addrspace(2) %sh, align 2
  %v = load i16, ptr addrspace(2) %fh, align 2
  ret i16 %v
}

define i64 @packed_edge(ptr addrspace(2) %base) addrspace(5) {
  %p = getelementptr i8, ptr addrspace(2) %base, i32 32767
  store i64 81985529216486895, ptr addrspace(2) %p, align 1
  %v = load i64, ptr addrspace(2) %p, align 1
  ret i64 %v
}
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
