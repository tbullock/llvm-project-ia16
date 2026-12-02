; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i8086 -filetype=obj -o %t.o < %s
; Optimized heatshrink and gzip select byte values through min/max DAG combines.
define i8 @unsigned_min(i8 %a, i8 %b) {
; CHECK-LABEL: unsigned_min:
; CHECK: cmp
; CHECK: j
  %c = icmp ult i8 %a, %b
  %v = select i1 %c, i8 %a, i8 %b
  ret i8 %v
}
define i8 @signed_max(i8 %a, i8 %b) {
; CHECK-LABEL: signed_max:
; CHECK: cmp
; CHECK: j
  %c = icmp sgt i8 %a, %b
  %v = select i1 %c, i8 %a, i8 %b
  ret i8 %v
}
define i8 @word_condition(i16 %a, i16 %b, i8 %x, i8 %y) {
; CHECK-LABEL: word_condition:
  %c = icmp sle i16 %a, %b
  %v = select i1 %c, i8 %x, i8 %y
  ret i8 %v
}
