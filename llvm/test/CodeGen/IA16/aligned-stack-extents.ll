; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/overflow.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=LIMIT
; CHECK-LABEL: aligned_limit:
; CHECK: andw $-16, %sp
; CHECK: subw $65504, %sp
; LIMIT: IA-16 static stack extent exceeds 65535 bytes
; Saved BP and SI, return address and worst-case word-aligned padding count
; towards the segment limit, independently of the runtime's available stack.
;--- valid.ll
define void @aligned_limit() noinline optnone {
  %p.extra = alloca [32752 x i8], align 16
  store volatile i8 1, ptr %p.extra
  %p = alloca [32752 x i8], align 16
  store volatile i8 1, ptr %p
  ret void
}
;--- overflow.ll
define void @aligned_overflow() noinline optnone {
  %p.extra = alloca [32752 x i8], align 16
  store volatile i8 1, ptr %p.extra
  %p.split = alloca [32752 x i8], align 16
  store volatile i8 1, ptr %p.split
  %p = alloca [16 x i8], align 16
  store volatile i8 1, ptr %p
  ret void
}
