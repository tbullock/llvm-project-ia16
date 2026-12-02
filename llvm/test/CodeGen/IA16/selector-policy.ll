; REQUIRES: ia16-registered-target, x86-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -fast-isel=false %s -o %t.sdag
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -fast-isel=true \
; RUN:   -fast-isel-abort=3 %s -o %t.fast-request
; RUN: diff %t.sdag %t.fast-request
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -fast-isel=true \
; RUN:   -fast-isel-abort=3 -stop-after=finalize-isel %s -o - \
; RUN:   | FileCheck %s --check-prefix=IA16-MIR
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 -global-isel=true \
; RUN:   -global-isel-abort=1 %s -o /dev/null 2>&1 \
; RUN:   | FileCheck %s --check-prefix=IA16-GLOBAL
; RUN: llc -mtriple=i386-unknown-none-elf -O0 -fast-isel=true \
; RUN:   %s -o /dev/null
; RUN: llc -mtriple=i386-unknown-none-elf -O0 -global-isel=true \
; RUN:   -global-isel-abort=1 %s -o /dev/null

; IA-16 has no FastISel implementation. A forced request must therefore remain
; on the IA-16 SelectionDAG path even with the strict abort setting. GlobalISel
; is rejected while IA-16 lacks the required pipeline hooks. The i386 controls
; keep both selector options available to the existing X86 target.

define i16 @add(i16 %a, i16 %b) {
  %sum = add i16 %a, %b
  ret i16 %sum
}

; IA16-MIR: class: ia16_gr16
; IA16-MIR: ADD16rr
; IA16-MIR: RET16

; IA16-GLOBAL: llc: error: target does not support generation of this file type
