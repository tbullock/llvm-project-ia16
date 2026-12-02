; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: not opt -passes=globaldce -disable-output %t/near.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/near.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/far.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/far.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/ss.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/ss.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/padding.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/padding.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/alloca.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/alloca.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/count.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/count.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/byval.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/byval.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/call.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/call.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not opt -passes=globaldce -disable-output %t/vaarg.ll 2>&1 | FileCheck %s
; RUN: not llc -O2 %t/vaarg.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: opt -passes="default<O2>" -disable-output %t/good.ll
; RUN: llc -O0 %t/good.ll -o /dev/null
; CHECK: IA-16 narrow allocated object exceeds 32767 bytes

;--- near.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@bad = internal global [32768 x i8] zeroinitializer

;--- far.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@bad = internal addrspace(1) global [32770 x i8] zeroinitializer

;--- ss.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@bad = internal addrspace(3) global [32768 x i8] zeroinitializer

;--- padding.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@bad = global { [32765 x i8], i16 } zeroinitializer

;--- alloca.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define internal void @unused() { %p = alloca [32768 x i8], addrspace(3)
 ret void }

;--- count.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define void @f() { %p = alloca i16, i128 18446744073709551617, addrspace(3)
 ret void }

;--- byval.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
declare void @f(ptr byval([32768 x i8]))

;--- call.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define void @f(ptr %p, ptr addrspace(4) %callee) { call addrspace(4) void %callee(ptr byval([32768 x i8]) %p)
 ret void }

;--- vaarg.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define internal void @unused(ptr %ap) { %p = va_arg ptr %ap, [32768 x i8]
 ret void }

;--- good.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@last = global [32767 x i8] zeroinitializer
@far = addrspace(1) global [32767 x i8] zeroinitializer
@external = external global [65535 x i8]
@huge = addrspace(2) global [131104 x i8] zeroinitializer
define void @f() { %p = alloca [32767 x i8], addrspace(3)
 ret void }
