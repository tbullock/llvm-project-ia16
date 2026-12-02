; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i8086 -filetype=obj -o %t.o < %s
; InstCombine narrows ScottFree's static int flag to i1 memory.
@flag = internal global i1 false, align 2
define i8 @get_flag() {
; CHECK-LABEL: get_flag:
; CHECK: movb
  %v=load i1, ptr @flag
  %r=zext i1 %v to i8
  ret i8 %r
}
define i16 @signed_flag() {
; CHECK-LABEL: signed_flag:
  %v=load i1, ptr @flag
  %r=sext i1 %v to i16
  ret i16 %r
}
define void @set_flag(i1 %v) {
; CHECK-LABEL: set_flag:
  store i1 %v, ptr @flag
  ret void
}
