; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O0 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=callw
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O2 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=callw
; RUN: llc -mtriple=ia16 -mcpu=i80186 -O0 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=callw
; RUN: llc -mtriple=ia16 -mcpu=i80186 -O2 -verify-machineinstrs < %s | FileCheck %s --implicit-check-not=callw
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O2 -verify-machineinstrs -filetype=obj < %s -o %t.o
;
; InstCombine can narrow a word expression used only for a byte store to i8
; multiplication. Promote that operation to the existing native word selector.
; The low byte is independent of the promoted operands' upper bits; extensions
; below must still apply to the wrapped byte result, not the full word product.

define i8 @byte_product(i8 %left, i8 %right) {
; CHECK-LABEL: byte_product:
; CHECK: {{^[ \t]+mulw[ \t]+%[a-z]+[ \t]*$}}
; CHECK: retw
  %product = mul i8 %left, %right
  ret i8 %product
}

define i16 @signed_byte_product(i8 %left, i8 %right) {
; CHECK-LABEL: signed_byte_product:
; CHECK: {{^[ \t]+mulw[ \t]+%[a-z]+[ \t]*$}}
; CHECK-NEXT: movb $0, %ah
; CHECK-NEXT: movw $128, %cx
; CHECK-NEXT: xorw %cx, %ax
; CHECK-NEXT: subw %cx, %ax
; CHECK: retw
  %product = mul i8 %left, %right
  %result = sext i8 %product to i16
  ret i16 %result
}

define i16 @unsigned_byte_product(i8 %left, i8 %right) {
; CHECK-LABEL: unsigned_byte_product:
; CHECK: {{^[ \t]+mulw[ \t]+%[a-z]+[ \t]*$}}
; CHECK-NEXT: movw $255, %cx
; CHECK-NEXT: andw %cx, %ax
; CHECK: retw
  %product = mul i8 %left, %right
  %result = zext i8 %product to i16
  ret i16 %result
}

define i8 @byte_times_seven(i8 %value) {
; CHECK-LABEL: byte_times_seven:
; CHECK: retw
  %product = mul i8 %value, 7
  ret i8 %product
}
