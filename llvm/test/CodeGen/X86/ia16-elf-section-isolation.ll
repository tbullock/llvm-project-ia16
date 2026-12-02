; REQUIRES: x86-registered-target
; RUN: llc -mtriple=i386-unknown-linux-gnu -filetype=obj -data-sections %s -o %t.32.o
; RUN: llvm-readobj --sections --symbols --section-groups %t.32.o | FileCheck %s --implicit-check-not=.neardata --implicit-check-not=.nearbss
; RUN: llc -mtriple=x86_64-unknown-linux-gnu -filetype=obj -data-sections %s -o %t.64.o
; RUN: llvm-readobj --sections --symbols --section-groups %t.64.o | FileCheck %s --implicit-check-not=.neardata --implicit-check-not=.nearbss
; Target storage-domain naming must leave ordinary ELF policy intact.
; CHECK: Name: .data.value
; CHECK: Name: .bss.zero
; CHECK: Name: .rodata.str1.1
; CHECK: SHF_MERGE
; CHECK: SHF_STRINGS
; CHECK: Name: .data.coalesced
; CHECK: SHF_GROUP
; CHECK: Name: .data.retained
; CHECK: SHF_GNU_RETAIN
; CHECK: Section(s) in group [
; CHECK: .data.coalesced
$coalesced = comdat any
@value = global i16 7
@zero = global i16 0
@string = private unnamed_addr constant [5 x i8] c"near\00"
@coalesced = linkonce_odr global i16 9, comdat
@retained = global i16 11
@llvm.used = appending global [1 x ptr] [ptr @retained], section "llvm.metadata"
