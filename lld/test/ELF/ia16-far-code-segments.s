# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj %s -o %t.o
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-medium.ld -o %t %t.o
# RUN: llvm-readelf -x .text -x .data -S -s %t | FileCheck %s

# A far code reference keeps the ABI v0.3 relocation triple in the object, but
# LLD must resolve it against the output section containing the target rather
# than the primary __ia16_code_base.  Fill the primary segment exactly so the
# .fartext target begins one 64 KiB segment later.  This is a relocation
# regression only; padding is not offered as runtime proof.

# CHECK-DAG: .text             PROGBITS        00000010
# CHECK-DAG: .fartext          PROGBITS        00010010
# CHECK-DAG: .data             PROGBITS        00000001
# CHECK-DAG: 00010010 {{.*}} far_target
# CHECK: Hex dump of section '.data':
# CHECK-NEXT: 0x00000001 00000110 00000210
# CHECK: Hex dump of section '.text':
# CHECK-NEXT: 0x00000010 9a000001 10

.section .data,"aw",@progbits
.globl far_pointer
far_pointer:
  .short 0
  .reloc .-2, R_386_16, far_target
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base

# Preserve the independent REL addend on the segment word: SEG16 remains
# (S+A)>>4 even when LLD substitutes the target output section for S.
.globl far_pointer_segment_addend
far_pointer_segment_addend:
  .short 0
  .reloc .-2, R_386_16, far_target
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0x10
  .reloc .-2, R_386_SEG16, __ia16_code_base

.section .text,"ax",@progbits
.globl _start
_start:
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, far_target
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .fill 65531, 1, 0xcc

.section .fartext,"ax",@progbits
.globl far_target
.type far_target,@function
far_target:
  lret
.size far_target, .-far_target
