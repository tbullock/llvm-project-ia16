; REQUIRES: ia16-registered-target
; RUN: llc -mcpu=i80286 -verify-machineinstrs -filetype=obj %s -o %t.o
; RUN: opt -mcpu=i80286 -passes='default<O2>' -S %s -o %t.ll
; RUN: llc -mcpu=i80286 -verify-machineinstrs -filetype=obj %t.ll -o %t.opt.o
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
declare void @llvm.va_start.p0(ptr)
declare void @llvm.va_copy.p0(ptr, ptr)
define i16 @cursor0(ptr %ap, ptr %copy, i16 %tag, ...) addrspace(5) {
 call void @llvm.va_start.p0(ptr %ap)
 call void @llvm.va_copy.p0(ptr %copy, ptr %ap)
 %n = va_arg ptr %copy, i16
 %p = va_arg ptr %copy, ptr addrspace(2)
 %v = load i16, ptr addrspace(2) %p, align 2
 %sum = add i16 %n, %v
 ret i16 %sum
}
declare void @llvm.va_start.p2(ptr addrspace(2))
declare void @llvm.va_copy.p2(ptr addrspace(2), ptr addrspace(2))
define i16 @cursor2(ptr addrspace(2) %ap, ptr addrspace(2) %copy, i16 %tag, ...) addrspace(5) {
 call void @llvm.va_start.p2(ptr addrspace(2) %ap)
 call void @llvm.va_copy.p2(ptr addrspace(2) %copy, ptr addrspace(2) %ap)
 %n = va_arg ptr addrspace(2) %copy, i16
 %p = va_arg ptr addrspace(2) %copy, ptr addrspace(2)
 %v = load i16, ptr addrspace(2) %p, align 2
 %sum = add i16 %n, %v
 ret i16 %sum
}
declare void @llvm.va_start.p3(ptr addrspace(3))
declare void @llvm.va_copy.p3(ptr addrspace(3), ptr addrspace(3))
define i16 @cursor3(ptr addrspace(3) %ap, ptr addrspace(3) %copy, i16 %tag, ...) addrspace(5) {
 call void @llvm.va_start.p3(ptr addrspace(3) %ap)
 call void @llvm.va_copy.p3(ptr addrspace(3) %copy, ptr addrspace(3) %ap)
 %n = va_arg ptr addrspace(3) %copy, i16
 %p = va_arg ptr addrspace(3) %copy, ptr addrspace(2)
 %v = load i16, ptr addrspace(2) %p, align 2
 %sum = add i16 %n, %v
 ret i16 %sum
}
