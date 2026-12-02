; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -mtriple=ia16 -code-model=tiny < %t/valid.ll | FileCheck %s
; RUN: llc -mtriple=ia16 -code-model=small < %t/valid.ll | FileCheck %s
; RUN: llc -mtriple=ia16 -code-model=medium < %t/valid.ll | FileCheck %s
; RUN: llc -mtriple=ia16 -code-model=large < %t/valid.ll | FileCheck %s
; RUN: not --crash llc -mtriple=ia16 -code-model=tiny < %t/range.ll 2>&1 | FileCheck %s --check-prefix=RANGE
; RUN: not --crash llc -mtriple=ia16 -code-model=small < %t/range.ll 2>&1 | FileCheck %s --check-prefix=RANGE
; RUN: opt -passes='default<O2>' -S %t/valid.ll -o %t/optimized.ll
; RUN: llc -mtriple=ia16 -code-model=tiny < %t/optimized.ll | FileCheck %s
; RUN: llc -mtriple=ia16 -code-model=small < %t/optimized.ll | FileCheck %s
; RUN: llc -mtriple=ia16 -code-model=large < %t/optimized.ll | FileCheck %s
; Integer width conversion precedes physical range checking and normalization.
; Literal addresses are observed as bits, never dereferenced.
; CHECK-LABEL: narrow:
; CHECK-NEXT: .long 305528832
; CHECK-LABEL: wide:
; CHECK-NEXT: .long 305528832
; CHECK-LABEL: wider:
; CHECK-NEXT: .long 305528832
; CHECK-LABEL: short:
; CHECK-NEXT: .long 131072
; CHECK-LABEL: plus:
; CHECK-NEXT: .long 305594368
; CHECK-LABEL: minus:
; CHECK-NEXT: .long 305463311
; CHECK-LABEL: far:
; CHECK-NEXT: .long 305397792
; CHECK-LABEL: bits:
; CHECK-NEXT: .long 305528832
; CHECK-LABEL: wide_bits:
; CHECK-NEXT: .quad 305528832
; CHECK-LABEL: null_plus:
; CHECK-NEXT: .long 65536
; RANGE: IA-16 huge initializer exceeds real-mode address range
;--- valid.ll
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
@narrow = global ptr addrspace(2) inttoptr (i32 305397792 to ptr addrspace(2))
@wide = global ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2))
@wider = global ptr addrspace(2) inttoptr (i128 1208925819614629480103968 to ptr addrspace(2))
@short = global ptr addrspace(2) inttoptr (i16 32 to ptr addrspace(2))
@plus = global ptr addrspace(2) getelementptr (i8, ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2)), i32 16)
@minus = global ptr addrspace(2) getelementptr (i8, ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2)), i32 -1)
@far = global ptr addrspace(1) inttoptr (i64 4600365088 to ptr addrspace(1))
@bits = global i32 ptrtoint (ptr addrspace(2) inttoptr (i64 4600365088 to ptr addrspace(2)) to i32)
@wide_bits = global i64 ptrtoint (ptr addrspace(2) inttoptr (i128 1208925819614629480103968 to ptr addrspace(2)) to i64)
@null_plus = global ptr addrspace(2) getelementptr (i8, ptr addrspace(2) null, i32 16)
;--- range.ll
@invalid = global ptr addrspace(2) inttoptr (i64 8589934591 to ptr addrspace(2))
