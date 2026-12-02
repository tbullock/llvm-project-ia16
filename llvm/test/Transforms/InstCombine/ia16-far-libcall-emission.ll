; RUN: split-file %s %t
; RUN: opt -passes=instcombine -S < %t/far.ll | FileCheck %s --check-prefix=FAR
; RUN: opt -passes='default<O2>' -S < %t/far.ll | FileCheck %s --check-prefix=FAR
; RUN: opt -passes=instcombine -S < %t/near.ll | FileCheck %s --check-prefix=NEAR
;--- far.ll
; A known-length strcmp must not synthesize an AS0 memcmp for far operands.
target datalayout = "e-m:e-p:16:16-p1:32:16-p2:32:16-p3:16:16-i32:16-i64:16-f64:16-f80:16-n8:16-S16-G1-A3"
target triple = "ia16-pc-dos-elf"
@text = private addrspace(1) constant [4 x i8] c"abc\00"
declare i16 @strcmp(ptr addrspace(1), ptr addrspace(1))
declare i16 @memcmp(ptr addrspace(1), ptr addrspace(1), i32)
define i1 @compare(ptr addrspace(1) dereferenceable(4) %p) {
; FAR-LABEL: define i1 @compare(
; FAR: call i16 @strcmp(ptr addrspace(1){{.*}}%p, ptr addrspace(1){{.*}}@text)
; FAR-NOT: call i16 @memcmp
  %r = call i16 @strcmp(ptr addrspace(1) %p, ptr addrspace(1) @text)
  %eq = icmp eq i16 %r, 0
  ret i1 %eq
}

;--- near.ll
; Compatible near-pointer replacements still use the existing optimization.
target datalayout = "e-m:e-p:16:16-i32:16-i64:16-f64:16-n8:16-S16"
target triple = "ia16-pc-dos-elf"
@near = private constant [4 x i8] c"abc\00"
declare i16 @strcmp(ptr, ptr)
define i1 @compare_near(ptr dereferenceable(4) %p) {
; NEAR-LABEL: define i1 @compare_near(
; NEAR: call i16 @memcmp(ptr{{.*}}%p, ptr{{.*}}@near, i32 4)
  %r = call i16 @strcmp(ptr %p, ptr @near)
  %eq = icmp eq i16 %r, 0
  ret i1 %eq
}
