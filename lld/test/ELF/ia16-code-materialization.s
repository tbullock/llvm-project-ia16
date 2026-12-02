# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj %s -o %t.o
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-medium.ld -o %t %t.o
# RUN: llvm-readelf -x .text -x .data %t | FileCheck %s
# RUN: ld.lld -m elf_i386 -r %t.o -o %t.partial
# RUN: ld.lld -m elf_i386 -r %t.partial -o %t.partial2
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-medium.ld -o %t.relinked %t.partial2
# RUN: llvm-readelf -x .text -x .data %t.relinked | FileCheck %s

# Separate instructions and contiguous constants must produce the same code
# pointer, even when the target is more than 64 KiB beyond the primary base.
# CHECK: Hex dump of section '.data':
# CHECK-NEXT: 0x00000001 00000110 00000110 00800110
# CHECK: Hex dump of section '.text':
# CHECK-NEXT: 0x00000010 b8000090 ba0110

.section .data,"aw",@progbits
  .short 0
  .reloc .-2, R_386_CODEOFF16, far_target
  .short 0
  .reloc .-2, R_386_CODESEG16, far_target
# Existing ABI code-pointer constants retain identical final pointer bits.
  .short 0
  .reloc .-2, R_386_16, far_target
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_CODEOFF16, high_target
  .short 0
  .reloc .-2, R_386_CODESEG16, high_target

.section .text,"ax",@progbits
.globl _start
_start:
  .byte 0xb8
  .short 0
  .reloc .-2, R_386_CODEOFF16, far_target
  .byte 0x90, 0xba
  .short 0
  .reloc .-2, R_386_CODESEG16, far_target
  .fill 65529, 1, 0xcc

.section .fartext,"ax",@progbits
.globl far_target, high_target
.type far_target,@function
far_target:
  lret
  .fill 32767, 1, 0xcc
.type high_target,@function
high_target:
  lret
