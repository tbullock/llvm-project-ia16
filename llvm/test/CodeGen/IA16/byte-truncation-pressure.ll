; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -code-model=large -O2 -verify-machineinstrs %s -o %t.s
; RUN: FileCheck %s < %t.s
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -code-model=large -O0 -verify-machineinstrs -filetype=obj %s -o %t.o
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i186 -code-model=large -O2 -verify-machineinstrs -filetype=obj %s -o %t.186.o
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i286 -code-model=large -O2 -verify-machineinstrs -filetype=obj %s -o %t.286.o
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -code-model=large -O2 -stop-after=finalize-isel %s -o - | FileCheck %s --check-prefix=ISEL
; ISEL-LABEL: name: word_byte_pressure
; ISEL: IA16_TRUNC16_8
; Actual captured full unlzh reproducer remains separate. This portable control
; stresses preserved word values, far pointers and byte truncations across calls.
; CHECK-NOT: %dil
; CHECK-NOT: %sil
; CHECK-LABEL: word_byte_pressure:
; CHECK-NOT: %dil
; CHECK-NOT: %sil
; CHECK: ret
; CHECK-NOT: %dil
; CHECK-NOT: %sil
target triple = "ia16-pc-dos-elf"
declare void @consume(i16, i16, i16, i16, i16) addrspace(5)
define i16 @word_byte_pressure(ptr addrspace(1) %p, ptr addrspace(1) %q, i16 %x, i16 %y, i16 %z, i16 %count) addrspace(5) {
entry:
  %a = load volatile i16, ptr addrspace(1) %p, align 2
  %b = load volatile i16, ptr addrspace(1) %q, align 2
  call addrspace(5) void @consume(i16 %a, i16 %b, i16 %x, i16 %y, i16 %z)
  %c = and i16 %count, 15
  %shift = lshr i16 %a, %c
  %byte = trunc i16 %shift to i8
  %address = getelementptr i8, ptr addrspace(1) %p, i16 %y
  store volatile i8 %byte, ptr addrspace(1) %address
  %xb = trunc i16 %x to i8
  %yb = trunc i16 %y to i8
  %zb = trunc i16 %z to i8
  %t0 = add i8 %xb, %yb
  %t1 = xor i8 %t0, %zb
  store volatile i8 %t1, ptr addrspace(1) %q
  %sum = add i16 %shift, %b
  %r = add i16 %sum, %z
  ret i16 %r
}
