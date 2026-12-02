; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -stop-after=finalize-isel -o - %s \
; RUN:   | FileCheck %s --implicit-check-not='$bx'

declare i16 @callee(i16)

define i16 @caller(i16 %value) {
  %result = call i16 @callee(i16 %value)
  ret i16 %result
}

; The gcc-ia16 20240218 cdecl baseline makes BX call-used and preserves
; SI, DI, BP, ES, SP, and SS.  Check the call's concrete register mask so a
; future prose-only change cannot silently reverse the implemented contract.
; CHECK: IA16_CALLpcrel16 @callee, CustomRegMask(
; CHECK-SAME: $bp
; CHECK-SAME: $di
; CHECK-SAME: $es
; CHECK-SAME: $si
; CHECK-SAME: $sp
; CHECK-SAME: $ss
; CHECK-SAME: ), implicit $sp
