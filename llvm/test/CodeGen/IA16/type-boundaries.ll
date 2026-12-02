; REQUIRES: ia16-registered-target, x86-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -O0 \
; RUN:   -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=O0
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -O2 \
; RUN:   -verify-machineinstrs -filetype=obj -o %t.o %s
; RUN: llvm-objdump -d --triple=ia16 %t.o \
; RUN:   | FileCheck %s --check-prefix=OBJ \
; RUN:   --implicit-check-not=' 66 ' --implicit-check-not=' 67 '
; RUN: llc -mtriple=i386-unknown-none-elf -O2 -verify-machineinstrs \
; RUN:   -filetype=obj -o %t.i386.o %s

; i8 and i16 are legal through argument, load, store, return, extension, and
; truncation boundaries. This is compiler/object/opcode proof; execution stays
; assigned to the later arithmetic and end-to-end rows.

define i8 @byte_roundtrip(ptr %p, i8 %v) {
; O0-LABEL: byte_roundtrip:
; O0: movb 6(%bp), %al
; O0: movw 4(%bp), %bx
; O0: movb %al, (%bx)
; O0: movb (%bx), %al
; O0: retw
  store i8 %v, ptr %p, align 1
  %r = load i8, ptr %p, align 1
  ret i8 %r
}

define i16 @word_roundtrip(ptr %p, i16 %v) {
; O0-LABEL: word_roundtrip:
; O0: movw 6(%bp), %ax
; O0: movw 4(%bp), %bx
; O0: movw %ax, (%bx)
; O0: movw (%bx), %ax
; O0: retw
  store i16 %v, ptr %p, align 2
  %r = load i16, ptr %p, align 2
  ret i16 %r
}

define i16 @byte_zext(ptr %p) {
; O0-LABEL: byte_zext:
; O0: movb (%bx), %al
; O0-NEXT: movb $0, %ah
; O0: retw
  %v = load i8, ptr %p, align 1
  %r = zext i8 %v to i16
  ret i16 %r
}

define i16 @byte_sext(ptr %p) {
; O0-LABEL: byte_sext:
; O0: movb (%bx), %al
; O0-NEXT: movb $0, %ah
; O0: movw $128, %cx
; O0: xorw %cx, %ax
; O0: subw %cx, %ax
; O0: retw
  %v = load i8, ptr %p, align 1
  %r = sext i8 %v to i16
  ret i16 %r
}

define i8 @word_trunc(i16 %v) {
; O0-LABEL: word_trunc:
; O0: movb 4(%bp), %al
; O0: retw
  %r = trunc i16 %v to i8
  ret i8 %r
}

; OBJ-LABEL: <byte_roundtrip>:
; OBJ: movb 0x6(%bp), %al
; OBJ: movb %al, (%bx)
; OBJ: retw
; OBJ-LABEL: <word_roundtrip>:
; OBJ: movw 0x6(%bp), %ax
; OBJ: movw %ax, (%bx)
; OBJ: retw
; OBJ-LABEL: <byte_zext>:
; OBJ: movb (%bx), %al
; OBJ-NEXT: movb $0x0, %ah
; OBJ: retw
; OBJ-LABEL: <byte_sext>:
; OBJ: movb (%bx), %al
; OBJ-NEXT: movb $0x0, %ah
; OBJ-NEXT: movw $0x80, %cx
; OBJ: xorw %cx, %ax
; OBJ: subw %cx, %ax
; OBJ: retw
; OBJ-LABEL: <word_trunc>:
; OBJ: movb 0x4(%bp), %al
; OBJ: retw
