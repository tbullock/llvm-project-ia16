; REQUIRES: ia16-registered-target
; RUN: opt -passes=speculative-execution -S %s | FileCheck %s --check-prefix=IR
; RUN: opt -passes=speculative-execution -S %s | llc -O2 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
; IR-LABEL: define i32 @conditional_mul
; IR: entry:
; IR-NEXT: br i1
; IR: then:
; IR-NEXT: %product = mul i32
; ASM-LABEL: conditional_mul:
; ASM: jne [[THEN:.LBB[0-9]+_1]]
; ASM-NEXT: jmp
; ASM-NEXT: [[THEN]]:
; ASM: mulw
; ASM: mulw
; ASM: mulw
; ASM: retw
; IR-LABEL: define i16 @conditional_add
; IR: entry:
; IR-NEXT: %sum = add i16
; IR-NEXT: br i1

target triple = "ia16-unknown-none-elf"
define i32 @conditional_mul(i1 %cond, i32 %a, i32 %b) {
entry:
  br i1 %cond, label %then, label %exit
then:
  %product = mul i32 %a, %b
  br label %exit
exit:
  %result = phi i32 [ 0, %entry ], [ %product, %then ]
  ret i32 %result
}
define i16 @conditional_add(i1 %cond, i16 %a, i16 %b) {
entry:
  br i1 %cond, label %then, label %exit
then:
  %sum = add i16 %a, %b
  br label %exit
exit:
  %result = phi i16 [ 0, %entry ], [ %sum, %then ]
  ret i16 %result
}
