; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -verify-machineinstrs -stop-after=finalize-isel %s -o - | FileCheck %s --check-prefix=MIR
; RUN: llc -mtriple=ia16 -mcpu=i8086 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=ASM --implicit-check-not=%sil --implicit-check-not=%dil --implicit-check-not=%bpl --implicit-check-not=%spl
; RUN: llc -mtriple=ia16 -mcpu=i8086 -verify-machineinstrs -filetype=obj %s -o %t.o
; A promoted byte select becomes a word PHI. A truncating store must retain
; the explicit ABCD-register restriction, rather than COPY an arbitrary word
; register into GR8. The real admitted jsmn runtime exercises register pressure.
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-pc-dos-elf"

define void @truncate_store(ptr %out, i16 %value) {
; MIR-LABEL: name: truncate_store
; A plain incoming word can instead be narrowed at its stack load.
; MIR: %[[BYTE:[0-9]+]]:gr8_norex = MOV8rm
; MIR: MOV8mr {{.*}}%[[BYTE]]
; ASM-LABEL: truncate_store:
  %byte = trunc i16 %value to i8
  store i8 %byte, ptr %out
  ret void
}

define void @select_store(ptr %out, i8 %input) {
; MIR-LABEL: name: select_store
; MIR: PHI
; MIR: %[[BYTE:[0-9]+]]:gr8_norex = IA16_TRUNC16_8
; MIR-NOT: COPY {{.*}}sub_8bit
; MIR: MOV8mr {{.*}}%[[BYTE]]
; ASM-LABEL: select_store:
  %equal = icmp eq i8 %input, 123
  %kind = select i1 %equal, i8 1, i8 2
  store i8 %kind, ptr %out
  ret void
}
