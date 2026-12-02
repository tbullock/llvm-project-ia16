; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/clobber.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/input.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/output.ll -o /dev/null 2>&1 | FileCheck %s
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -verify-machineinstrs %t/ordinary.ll -o - | FileCheck %s --check-prefix=ORDINARY
; CHECK: error: IA-16 inline assembly cannot use SI in a stack-realigned function
; ORDINARY-LABEL: ordinary:
; ORDINARY: movw $17, %si
;--- clobber.ll
define void @clobber() {
  %p = alloca i16, align 16
  store volatile i16 1, ptr %p
  call void asm sideeffect "", "~{si}"()
  ret void
}
;--- input.ll
define void @input() {
  %p = alloca i16, align 16
  store volatile i16 1, ptr %p
  call void asm sideeffect "", "{si}"(i16 17)
  ret void
}
;--- output.ll
define i16 @output() {
  %p = alloca i16, align 16
  store volatile i16 1, ptr %p
  %v = call i16 asm sideeffect "", "={si}"()
  ret i16 %v
}
;--- ordinary.ll
define void @ordinary() {
  call void asm sideeffect "", "{si}"(i16 17)
  ret void
}
