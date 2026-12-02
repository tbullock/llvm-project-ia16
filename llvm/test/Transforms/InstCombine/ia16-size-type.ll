; RUN: opt -passes=instcombine -S %s | FileCheck %s
; IA16 size_t32 is independent of AS0's 16-bit pointer/index width.
target datalayout = "e-m:e-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-unknown-none-elf"
@text = private constant [4 x i8] c"abc\00"
declare i32 @strlen(ptr)
; CHECK-LABEL: define i32 @length(
; CHECK-NEXT: ret i32 3
define i32 @length() {
  %n = call i32 @strlen(ptr @text)
  ret i32 %n
}

declare void @escape(ptr)
; The stack guard must see the original extent, including bits above SP.
; CHECK-LABEL: define void @allocation32(
; CHECK: alloca i8, i32 %n{{.*}}, addrspace(3)
define void @allocation32(i32 %n) {
  %p = alloca i8, i32 %n, align 2, addrspace(3)
  %near = addrspacecast ptr addrspace(3) %p to ptr
  call void @escape(ptr %near)
  ret void
}
; CHECK-LABEL: define void @allocation64(
; CHECK: alloca i16, i64 %n{{.*}}, addrspace(3)
define void @allocation64(i64 %n) {
  %p = alloca i16, i64 %n, align 2, addrspace(3)
  %near = addrspacecast ptr addrspace(3) %p to ptr
  call void @escape(ptr %near)
  ret void
}
; Constant canonicalization may move the count into the element type, but
; must retain the complete extent for a nonentry allocation.
; CHECK-LABEL: define void @allocation_constant(
; CHECK: alloca [32767 x i8]{{.*}}, addrspace(3)
define void @allocation_constant(i1 %c) {
  br i1 %c, label %allocate, label %done
allocate:
  %p = alloca i8, i32 32767, align 2, addrspace(3)
  %near = addrspacecast ptr addrspace(3) %p to ptr
  call void @escape(ptr %near)
  br label %done
done:
  ret void
}
