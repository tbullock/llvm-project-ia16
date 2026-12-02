# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj %t/a.s -o %t/a.o
# RUN: llvm-mc -triple=i386 -filetype=obj %t/b.s -o %t/b.o
# RUN: ld.lld -m elf_i386 -N --gc-sections --emit-relocs -T %t/layout.ld %t/a.o %t/b.o -o %t/out
# RUN: llvm-readobj --symbols --hex-dump=.neardata --relocations %t/out | FileCheck %s
# CHECK: R_386_16 coalesced
# CHECK: R_386_16 far_value
# CHECK: Name: coalesced
# CHECK: Section: .neardata
# CHECK: Name: far_value
# CHECK: Value: 0x11000
# CHECK: Section: .data
# CHECK: Name: retained
# CHECK: Section: .neardata
# CHECK: Hex dump of section '.neardata':
# CHECK: 11002200

#--- a.s
.section .text,"ax"
.globl _start
_start:
.word coalesced
# Far offset remains an existing relocation pair, not a DS-only check.
.word far_value
.reloc .-2, R_386_SUB16, __ia16_data_base
.section .neardata.coalesced,"awG",@progbits,coalesced,comdat
.globl coalesced
.type coalesced,@object
coalesced: .short 0x11
.size coalesced,2
.section .neardata.retained,"awR",@progbits
.globl retained
retained: .short 0x22
.section .data,"aw"
.globl far_value
far_value: .short 0x33
#--- b.s
.section .neardata.coalesced,"awG",@progbits,coalesced,comdat
.globl coalesced
.type coalesced,@object
coalesced: .short 0x99
.size coalesced,2
#--- layout.ld
ENTRY(_start)
SECTIONS {
 . = 2;
 .neardata : { *(.neardata .neardata.*) }
 . = 0x100;
 .text : { *(.text) }
 . = 0x11000;
 __ia16_data_base = .;
 .data : { *(.data) }
}
