; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -o - %s | FileCheck %s
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -filetype=obj -o %t.o %s
; CHECK: p:
; CHECK-NEXT: .long 305528832
; CHECK: q:
; CHECK: .reloc {{.*}}, R_386_HUGE32, blob
; CHECK: .long 131073

target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-pc-dos-elf"

; 0x1234:0x000f + 17 must not silently encode as 0x1234:0x0020.
@p = global ptr addrspace(2) getelementptr (i8, ptr addrspace(2) inttoptr (i32 305397775 to ptr addrspace(2)), i32 17)

@blob = addrspace(2) global [196610 x i8] zeroinitializer
@q = global ptr addrspace(2) getelementptr ([196610 x i8], ptr addrspace(2) @blob, i32 0, i32 131073)
