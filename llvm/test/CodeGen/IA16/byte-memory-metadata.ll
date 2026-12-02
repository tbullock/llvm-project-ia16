; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -O2 -verify-machineinstrs -stop-after=finalize-isel %s -o - | FileCheck %s

define i8 @volatile_byte(ptr %source, ptr %destination) {
; CHECK-LABEL: name: volatile_byte
; CHECK: MOV8rm{{.*}}(volatile load (s8) from %ir.source)
; CHECK: MOV8mr{{.*}}(volatile store (s8) into %ir.destination)
  %value = load volatile i8, ptr %source, align 1
  store volatile i8 %value, ptr %destination, align 1
  ret i8 %value
}
