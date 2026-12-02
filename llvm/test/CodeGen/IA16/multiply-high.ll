; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i80186 -O2 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O2 -verify-machineinstrs -filetype=obj < %s -o %t.o
;
; High-only products must use the original 8086 full DX:AX multiply, retaining DX
; even when AX's low word is unused. This also supports reciprocal division.

define i16 @unsigned_high(i16 %left, i16 %right) {
; CHECK-LABEL: unsigned_high:
; CHECK: {{^[ \t]+mulw[ \t]+%[a-z]+[ \t]*$}}
; CHECK: movw %dx, %ax
  %l = zext i16 %left to i32
  %r = zext i16 %right to i32
  %product = mul i32 %l, %r
  %high = lshr i32 %product, 16
  %result = trunc i32 %high to i16
  ret i16 %result
}

define i16 @signed_high(i16 %left, i16 %right) {
; CHECK-LABEL: signed_high:
; CHECK: {{^[ \t]+imulw[ \t]+%[a-z]+[ \t]*$}}
; CHECK: movw %dx, %ax
  %l = sext i16 %left to i32
  %r = sext i16 %right to i32
  %product = mul i32 %l, %r
  %high = ashr i32 %product, 16
  %result = trunc i32 %high to i16
  ret i16 %result
}

define i16 @unsigned_divide_three(i16 %value) {
; CHECK-LABEL: unsigned_divide_three:
; CHECK: {{^[ \t]+mulw[ \t]+%[a-z]+[ \t]*$}}
; CHECK-NOT: divw
; CHECK: retw
  %result = udiv i16 %value, 3
  ret i16 %result
}
