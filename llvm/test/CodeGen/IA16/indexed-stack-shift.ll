; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s
;
; Wide variable shifts can expand through an indexed temporary stack buffer.
; UnknownStack memory retains SS when the base moves into BX/SI/DI. Hosted
; far-data models can have DS != SS, so the default data segment is incorrect.
define void @shift_left(ptr addrspace(3) %out, i64 %value, i16 %count) optsize {
  %wide_count = zext i16 %count to i64
  %result = shl i64 %value, %wide_count
  store i64 %result, ptr addrspace(3) %out, align 2
  ret void
}
; CHECK-LABEL: shift_left:
; CHECK: movw %ss:(%{{bx|si|di}}), %
; CHECK: retw

define void @shift_right(ptr addrspace(3) %out, i64 %value, i16 %count) optsize {
  %wide_count = zext i16 %count to i64
  %result = lshr i64 %value, %wide_count
  store i64 %result, ptr addrspace(3) %out, align 2
  ret void
}
; CHECK-LABEL: shift_right:
; CHECK: movw %ss:(%{{bx|si|di}}), %
; CHECK: retw
