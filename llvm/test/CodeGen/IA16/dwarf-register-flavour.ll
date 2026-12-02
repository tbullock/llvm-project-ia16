; REQUIRES: ia16-registered-target, x86-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -filetype=obj %s -o %t
; RUN: llvm-dwarfdump --eh-frame %t | FileCheck %s --check-prefix=IA16
; RUN: llc -mtriple=i386-unknown-linux-gnu -filetype=obj %s -o %t
; RUN: llvm-dwarfdump --eh-frame %t | FileCheck %s --check-prefix=I386
;
; IA-16 uses the i386 ELF container and register numbers, with a two-byte
; return address. Its register mapping must not replace i386's register names.
; IA16: Data alignment factor: -2
; IA16: DW_CFA_def_cfa: ESP +2
; IA16: DW_CFA_offset: EIP -2
; I386: Data alignment factor: -4
; I386: DW_CFA_def_cfa: ESP +4
; I386: DW_CFA_offset: EIP -4

define void @f() uwtable {
  ret void
}
