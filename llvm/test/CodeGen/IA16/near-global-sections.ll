; REQUIRES: ia16-registered-target
; RUN: llc -filetype=obj -data-sections %s -o %t.o
; RUN: llvm-readobj --sections --symbols --section-groups %t.o | FileCheck %s
; RUN: llc -filetype=obj -data-sections -unique-section-names=false %s -o %t.noname.o
; RUN: llvm-readobj --sections --symbols --section-groups %t.noname.o | FileCheck %s --check-prefix=NONAME
; CHECK: Name: .neardata.value
; CHECK: Name: .nearbss.zero
; CHECK: Name: .neardata.ro.str1.1
; CHECK: SHF_MERGE
; CHECK: SHF_STRINGS
; CHECK: Name: .neardata.coalesced
; CHECK: SHF_GROUP
; CHECK: Name: .neardata.retained
; CHECK: SHF_GNU_RETAIN
; CHECK: Name: coalesced
; CHECK: Section(s) in group [
; CHECK: .neardata.coalesced
; NONAME: Name: .neardata
; NONAME: Name: .nearbss
; NONAME: SHF_GROUP
; NONAME: SHF_GNU_RETAIN
; NONAME: Section(s) in group [
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
$coalesced = comdat any
@value = global i16 7
@zero = global i16 0
@string = private unnamed_addr constant [5 x i8] c"near\00"
@coalesced = linkonce_odr global i16 9, comdat
@retained = global i16 11
@llvm.used = appending global [1 x ptr] [ptr @retained], section "llvm.metadata"
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"compact"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
