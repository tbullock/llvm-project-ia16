; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,OLD
; RUN: llc -mtriple=ia16 -mcpu=i8088 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,OLD
; RUN: llc -mtriple=ia16 -mcpu=i80186 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,NEW
; RUN: llc -mtriple=ia16 -mcpu=i80188 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,NEW
; RUN: llc -mtriple=ia16 -mcpu=i80286 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,NEW

; These emitted sequences explain the corresponding integer TTI estimates.
define i32 @word_carry(i32 %a, i32 %b) {
; CHECK-LABEL: word_carry:
; CHECK: addw
; CHECK: adcw
; CHECK: retw
  %v = add i32 %a, %b
  ret i32 %v
}
define i32 @multiply_words(i32 %a, i32 %b) {
; CHECK-LABEL: multiply_words:
; CHECK: mulw
; CHECK: mulw
; CHECK: mulw
; CHECK: addw
; CHECK: addw
; CHECK: retw
  %v = mul i32 %a, %b
  ret i32 %v
}
define i64 @multiply_helper(i64 %a, i64 %b) {
; CHECK-LABEL: multiply_helper:
; CHECK: callw __muldi3
; CHECK: retw
  %v = mul i64 %a, %b
  ret i64 %v
}
define i16 @shift_three(i16 %a) {
; CHECK-LABEL: shift_three:
; OLD: shlw %ax
; OLD-NEXT: shlw %ax
; OLD-NEXT: shlw %ax
; NEW: shlw $3, %ax
; CHECK: retw
  %v = shl i16 %a, 3
  ret i16 %v
}
define i16 @shift_four(i16 %a) {
; CHECK-LABEL: shift_four:
; OLD: movb $4, %cl
; OLD: shlw %cl, %ax
; NEW: shlw $4, %ax
; CHECK: retw
  %v = shl i16 %a, 4
  ret i16 %v
}
define i32 @variable_shift(i32 %a, i32 %b) {
; CHECK-LABEL: variable_shift:
; CHECK: callw __ashlsi3
; CHECK: retw
  %v = shl i32 %a, %b
  ret i32 %v
}
define i32 @constant_word_shift(i32 %a) {
; CHECK-LABEL: constant_word_shift:
; CHECK: movw $0, %ax
; CHECK-NOT: call
; CHECK-NOT: shl
; CHECK: retw
  %v = shl i32 %a, 16
  ret i32 %v
}
define i16 @byte_zero(i8 %a) {
; CHECK-LABEL: byte_zero:
; CHECK: movb 4(%bp), %al
; CHECK-NEXT: movb $0, %ah
; CHECK: retw
  %v = zext i8 %a to i16
  ret i16 %v
}
define i16 @byte_sign(i8 %a) {
; CHECK-LABEL: byte_sign:
; CHECK: movb 4(%bp), %al
; CHECK-NEXT: movb $0, %ah
; CHECK-NEXT: movw $128, [[BIAS:%[a-z]+]]
; CHECK-NEXT: xorw [[BIAS]], %ax
; CHECK-NEXT: subw [[BIAS]], %ax
; CHECK: retw
  %v = sext i8 %a to i16
  ret i16 %v
}
; Regression: byte division used to be incorrectly marked legal and failed
; selection. All byte div/rem operations must promote to the word interface.
define i8 @unsigned_byte_divide(i8 %a, i8 %b) {
; CHECK-LABEL: unsigned_byte_divide:
; CHECK-DAG: movb $0, %ah
; CHECK-DAG: movb $0, %ch
; CHECK: movw $0, %dx
; CHECK-NEXT: divw %cx
; CHECK: retw
  %v = udiv i8 %a, %b
  ret i8 %v
}
define i8 @unsigned_byte_remainder(i8 %a, i8 %b) {
; CHECK-LABEL: unsigned_byte_remainder:
; CHECK: divw
; CHECK: retw
  %v = urem i8 %a, %b
  ret i8 %v
}
define i8 @signed_byte_divide(i8 %a, i8 %b) {
; CHECK-LABEL: signed_byte_divide:
; OLD: callw __divhi3
; NEW: cwtd
; NEW: idivw
; CHECK: retw
  %v = sdiv i8 %a, %b
  ret i8 %v
}
define i8 @signed_byte_remainder(i8 %a, i8 %b) {
; CHECK-LABEL: signed_byte_remainder:
; OLD: callw __modhi3
; NEW: cwtd
; NEW: idivw
; CHECK: retw
  %v = srem i8 %a, %b
  ret i8 %v
}
define i16 @signed_word_divide(i16 %a, i16 %b) {
; CHECK-LABEL: signed_word_divide:
; OLD: callw __divhi3
; NEW: cwtd
; NEW: idivw
; CHECK: retw
  %v = sdiv i16 %a, %b
  ret i16 %v
}

define i64 @variable_quad_shift(i64 %a, i64 %b) {
; CHECK-LABEL: variable_quad_shift:
; CHECK: subw ${{[0-9]+}}, %sp
; CHECK: leaw
; CHECK: shrb
; CHECK: andb
; CHECK: %ss:
; CHECK: shlw %cl
; CHECK: orw
; CHECK-NOT: call
; CHECK: retw
  %v = shl i64 %a, %b
  ret i64 %v
}

define i8 @unsigned_byte_pair(i8 %a, i8 %b) {
; CHECK-LABEL: unsigned_byte_pair:
; CHECK: divw
; CHECK-NOT: divw
; CHECK: addb
; CHECK: retw
  %q = udiv i8 %a, %b
  %r = urem i8 %a, %b
  %v = add i8 %q, %r
  ret i8 %v
}

define i8 @signed_byte_pair(i8 %a, i8 %b) {
; CHECK-LABEL: signed_byte_pair:
; OLD: callw __divhi3
; OLD: mulw
; OLD: subb
; NEW: cwtd
; NEW: idivw
; NEW-NOT: idivw
; CHECK: addb
; CHECK: retw
  %q = sdiv i8 %a, %b
  %r = srem i8 %a, %b
  %v = add i8 %q, %r
  ret i8 %v
}
