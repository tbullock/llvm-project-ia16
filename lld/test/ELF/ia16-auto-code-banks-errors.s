# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=SHAPE=1 %s -o %t.shape.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.shape.o -o %t 2>&1 | FileCheck %s --check-prefix=SHAPE
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=BIG=1 %s -o %t.big.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.big.o -o %t 2>&1 | FileCheck %s --check-prefix=BIG
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=COMPONENT=1 %s -o %t.component.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.component.o -o %t 2>&1 | FileCheck %s --check-prefix=COMPONENT
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=AS4DATA=1 %s -o %t.as4.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.as4.o -o %t 2>&1 | FileCheck %s --check-prefix=AS4DATA
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=MALFORMED=1 %s -o %t.malformed.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.malformed.o -o %t 2>&1 | FileCheck %s --check-prefix=MALFORMED
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=UNKNOWN=1 %s -o %t.unknown.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.unknown.o -o %t 2>&1 | FileCheck %s --check-prefix=MALFORMED
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=UNRESOLVED=1 %s -o %t.unresolved.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.unresolved.o -o %t 2>&1 | FileCheck %s --check-prefix=UNRESOLVED
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=CROSSPIN=1 %s -o %t.pin.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.pin.o -o %t 2>&1 | FileCheck %s --check-prefix=CROSSPIN
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=AS4CONFLICT=1 %s -o %t.conflict.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.conflict.o -o %t 2>&1 | FileCheck %s --check-prefix=AS4CONFLICT
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=ALIGNMENT=1 %s -o %t.align.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.align.o -o %t 2>&1 | FileCheck %s --check-prefix=ALIGNMENT
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=PROTECTED=1 %s -o %t.pm.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.pm.o -o %t 2>&1 | FileCheck %s --check-prefix=NOTE
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=NONIA16=1 %s -o %t.i386.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.i386.o -o %t 2>&1 | FileCheck %s --check-prefix=NOTE
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=IMAGE=1 %s -o %t.image.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.image.o -o %t 2>&1 | FileCheck %s --check-prefix=IMAGE
# RUN: llvm-mc -triple=i386 -filetype=obj %s -o %t.o
# RUN: echo 'SECTIONS { .text : { *(.text .text.*) } }' > %t.ld
# RUN: not ld.lld -N --ia16-auto-code-banks -T %t.ld %t.o -o %t 2>&1 | FileCheck %s --check-prefix=SCRIPT
# RUN: echo 'SECTIONS { .text : { *(SORT(.text.*)) } __ia16_auto_code_bank_pool_medium = .; .fartext : { *(.fartext .fartext.*) } }' > %t.sort.ld
# RUN: not ld.lld -N --ia16-auto-code-banks -T %t.sort.ld %t.o -o %t 2>&1 | FileCheck %s --check-prefix=SORT
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=OVERLAP=1 %s -o %t.overlap.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.overlap.o -o %t 2>&1 | FileCheck %s --check-prefix=OVERLAP
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=FARADDEND=1 %s -o %t.faraddend.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.faraddend.o -o %t 2>&1 | FileCheck %s --check-prefix=ADDEND
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=MIXED=1 %s -o %t.mixed.o
# RUN: echo 'SECTIONS { . = 16; __ia16_code_base = .; .text : { *(.text) *(.rodata) *(.text.*) } __ia16_auto_code_bank_pool_medium = .; .fartext : { *(.fartext .fartext.*) } }' > %t.mixed.ld
# RUN: not ld.lld -N --ia16-auto-code-banks -T %t.mixed.ld %t.mixed.o -o %t 2>&1 | FileCheck %s --check-prefix=MIXED

# SHAPE: unsupported movable executable section
# BIG: unsplittable IA-16 executable input section is 65537 bytes; limit is 65536; compile with -ffunction-sections
# COMPONENT: IA-16 near-connected component exceeds one 65536-byte bank
# COMPONENT: .text.target
# COMPONENT: .text.other
# AS4DATA: AS4 near-code expression in data is unsupported
# MALFORMED: unsupported or malformed IA-16 code relocation
# UNRESOLVED: IA-16 code relocation requires a live owned executable target: missing
# CROSSPIN: near-connected IA-16 component has incompatible explicit bank placements
# AS4CONFLICT: AS4 primary-bank constraint conflicts with explicit code placement
# ALIGNMENT: IA-16 bank alignment exceeds 65536
# NOTE: requires IA-16 ABI and real-mode notes on every object
# IMAGE: exceeds the 20-bit real-mode address space
# SCRIPT: requires a marked medium, large or huge IA-16 script
# SORT: does not support SORT
# OVERLAP: ambiguous overlapping IA-16 code expression
# ADDEND: IA-16 code expression effective target target + -1 is outside its owned executable input section
# MIXED: does not support mixed executable and nonexecutable code-bank inputs

.section .text,"ax",@progbits
.globl _start
_start:
.ifdef FARADDEND
  .short -1
  .reloc .-2, R_386_16, target
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
.endif
.ifdef CROSSPIN
  .short 0
  .reloc .-2, R_386_PC16, explicit
.endif
.ifdef AS4CONFLICT
  .short 0
  .reloc .-2, R_386_16, explicit
  .reloc .-2, R_386_SUB16, __ia16_code_base
.endif
.ifdef UNRESOLVED
  .short 0
  .reloc .-2, R_386_PC16, missing
.endif
.ifdef UNKNOWN
  .long 0
  .reloc .-4, R_386_32, target
.endif
.ifdef MALFORMED
  .short 0
  .reloc .-2, R_386_16, target
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .reloc .-2, R_386_SUB16, __ia16_code_base
.endif
  lret

.section .text.target,"ax",@progbits
.ifdef ALIGNMENT
.p2align 17
.endif
.globl target
.type target,@function
target:
.ifdef BIG
  .fill 65537, 1, 0xcb
.else
.ifdef COMPONENT
  .short 0
  .reloc .-2, R_386_PC16, other
  .fill 39998, 1, 0xcb
.else
  lret
.endif
.endif
.size target, .-target

.ifdef COMPONENT
.section .text.other,"ax",@progbits
.globl other
.type other,@function
other:
  .fill 40000, 1, 0xcb
.size other, .-other
.endif
.ifdef SHAPE
.section .text.numeric,"ax",@progbits
  lret
.endif
.ifdef AS4DATA
.section .data,"aw",@progbits
  .short 0
  .reloc .-2, R_386_16, target
  .reloc .-2, R_386_SUB16, __ia16_code_base
.endif
.ifdef CROSSPIN
.section .fartext,"ax",@progbits
explicit:
  lret
.endif
.ifdef AS4CONFLICT
.section .fartext,"ax",@progbits
explicit:
  lret
.endif
.ifdef IMAGE
.section .hugedata,"aw",@progbits
  .fill 1048576, 1, 0
.endif
.ifdef OVERLAP
.section .data,"aw",@progbits
  .short 0
  .short 0
  .reloc 0, R_386_32, data_symbol
  .reloc 2, R_386_16, target
  .reloc 2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc 4, R_386_SEG16, __ia16_code_base
data_symbol:
  .short 0
.endif
.ifdef MIXED
.section .rodata,"a",@progbits
  .byte 0xaa
.endif

.ifndef NONIA16
.section .note.ia16.abi,"",@note
.p2align 2
.long 5, 13, 1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.5"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.ifdef PROTECTED
.long 5, 20, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.else
.long 5, 15, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:real"
.endif
.p2align 2
.endif
