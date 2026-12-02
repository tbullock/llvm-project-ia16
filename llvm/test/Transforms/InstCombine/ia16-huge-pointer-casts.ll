; RUN: opt -passes=instcombine -S %s | FileCheck %s
; RUN: opt -passes='default<O2>' -S %s | FileCheck %s --check-prefixes=CHECK,O2
; Unstable AS2 construction and arithmetic cannot be replaced by operations
; on the packed integer representation. Stable integral casts still fold.
target datalayout = "e-m:e-p:16:16-p1:32:16:16:16-p2:32:16:16:32-ni:2"
target triple = "ia16-pc-dos-elf"

; CHECK: @bits = {{.*}}global i32 ptrtoint (ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2)) to i32)
; CHECK: @wide_bits = {{.*}}global i64 ptrtoint (ptr addrspace(2) inttoptr (i128 1208925819614629480103968 to ptr addrspace(2)) to i64)
; O2: @far_bits = {{.*}}global i32 305397792
@bits = global i32 ptrtoint (ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2)) to i32)
@wide_bits = global i64 ptrtoint (ptr addrspace(2) inttoptr (i128 1208925819614629480103968 to ptr addrspace(2)) to i64)
@far_bits = global i32 ptrtoint (ptr addrspace(1) inttoptr (i64 4600365088 to ptr addrspace(1)) to i32)

define i32 @construct(i32 %bits) {
; CHECK-LABEL: define i32 @construct(
; CHECK: inttoptr i32 %bits to ptr addrspace(2)
; CHECK: ptrtoint ptr addrspace(2)
 %p = inttoptr i32 %bits to ptr addrspace(2)
 %r = ptrtoint ptr addrspace(2) %p to i32
 ret i32 %r
}
define i32 @observe(i32 %bits, i32 %offset) {
; CHECK-LABEL: define i32 @observe(
; CHECK: inttoptr i32 %bits to ptr addrspace(2)
; CHECK: getelementptr i8, ptr addrspace(2)
; CHECK: ptrtoint ptr addrspace(2)
 %p = inttoptr i32 %bits to ptr addrspace(2)
 %q = getelementptr i8, ptr addrspace(2) %p, i32 %offset
 %r = ptrtoint ptr addrspace(2) %q to i32
 ret i32 %r
}
define i1 @packed_add(ptr addrspace(2) %p, i32 %offset, ptr addrspace(2) %other) {
; CHECK-LABEL: define i1 @packed_add(
; CHECK: ptrtoint ptr addrspace(2) %p to i32
; CHECK: add i32
; CHECK: inttoptr i32
 %bits = ptrtoint ptr addrspace(2) %p to i32
 %sum = add i32 %bits, %offset
 %q = inttoptr i32 %sum to ptr addrspace(2)
 %r = icmp eq ptr addrspace(2) %q, %other
 ret i1 %r
}
define i32 @cancel(ptr addrspace(2) %p, i32 %x) {
; CHECK-LABEL: define i32 @cancel(
; CHECK: ptrtoaddr ptr addrspace(2) %p to i32
; CHECK: getelementptr i8, ptr addrspace(2)
; CHECK: ptrtoaddr ptr addrspace(2)
 %bits = ptrtoaddr ptr addrspace(2) %p to i32
 %offset = sub i32 %x, %bits
 %q = getelementptr i8, ptr addrspace(2) %p, i32 %offset
 %r = ptrtoaddr ptr addrspace(2) %q to i32
 ret i32 %r
}
define i32 @integral(i32 %bits) {
; CHECK-LABEL: define i32 @integral(
; CHECK: ret i32 %bits
 %p = inttoptr i32 %bits to ptr addrspace(1)
 %r = ptrtoint ptr addrspace(1) %p to i32
 ret i32 %r
}
