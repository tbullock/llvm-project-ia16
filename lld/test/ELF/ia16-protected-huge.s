# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj %t/input.s -o %t/input.o
# RUN: ld.lld -m elf_i386 -T %t/layout.ld --emit-relocs %t/input.o -o %t/direct
# RUN: llvm-objdump -s -j .pointers -j .ia16.phuge %t/direct | FileCheck %s --check-prefix=DATA
# RUN: ld.lld -m elf_i386 -r %t/input.o -o %t/partial.o
# RUN: ld.lld -m elf_i386 -r %t/partial.o -o %t/partial2.o
# RUN: ld.lld -m elf_i386 -T %t/layout.ld --emit-relocs %t/partial2.o -o %t/frompartial
# RUN: llvm-objdump -s -j .pointers -j .ia16.phuge %t/frompartial | FileCheck %s --check-prefix=DATA
# RUN: llvm-ar crs %t/archive.a %t/input.o
# RUN: ld.lld -m elf_i386 -T %t/layout.ld -u _start --gc-sections %t/archive.a -o %t/archive
# RUN: llvm-objdump -s -j .ia16.phuge %t/archive | FileCheck %s --check-prefix=FEATURE
# DATA: Contents of section .ia16.phuge:
# DATA-NEXT: {{.*}}00064850
# DATA: Contents of section .pointers:
# DATA-NEXT: {{[ ]*}}90022 01000800 22000900 01fe0400 00007000
# DATA-NEXT: {{[ ]*}}90032 70000700 010100
# FEATURE: Contents of section .ia16.phuge:
# FEATURE-NEXT: {{.*}}00064850
# RUN: llvm-mc -triple=i386 -filetype=obj %t/missing.s -o %t/missing.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/missing.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/missing.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/missing.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# MISSING: missing retained protected huge feature relocation
# RUN: llvm-mc -triple=i386 -filetype=obj %t/bad-addend.s -o %t/bad-addend.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/bad-addend.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BAD-ADDEND
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/bad-addend.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BAD-ADDEND
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/bad-addend.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BAD-ADDEND
# BAD-ADDEND: feature requires a zero addend
# RUN: llvm-mc -triple=i386 -filetype=obj %t/short.s -o %t/short.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/short.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=SHORT
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/short.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=SHORT
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/short.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=SHORT
# SHORT: requires a 4-byte field
# RUN: llvm-mc -triple=i386 -filetype=obj %t/unretained.s -o %t/unretained.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/unretained.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNRETAINED
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/unretained.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNRETAINED
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/unretained.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNRETAINED
# UNRETAINED: invalid protected huge feature marker
# RUN: llvm-mc -triple=i386 -filetype=obj %t/wrong-symbol.s -o %t/wrong-symbol.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/wrong-symbol.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=WRONG-SYMBOL
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/wrong-symbol.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=WRONG-SYMBOL
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/wrong-symbol.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=WRONG-SYMBOL
# WRONG-SYMBOL: invalid protected huge feature marker
# RUN: llvm-mc -triple=i386 -filetype=obj %t/real.s -o %t/real.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=REAL
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=REAL
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=REAL
# REAL: requires ABI 0.6 and explicit protected mode
# RUN: llvm-mc -triple=i386 -filetype=obj %t/old.s -o %t/old.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/old.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=OLD
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/old.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=OLD
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/old.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=OLD
# OLD: protected huge relocation requires ABI 0.6
# RUN: llvm-mc -triple=i386 -filetype=obj %t/unknown.s -o %t/unknown.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/unknown.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/unknown.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/unknown.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# UNKNOWN: unknown IA-16 ABI identity
# RUN: llvm-mc -triple=i386 -filetype=obj %t/alignment.s -o %t/alignment.o
# RUN: not ld.lld -m elf_i386  -e 0 %t/alignment.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALIGNMENT
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/alignment.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALIGNMENT
# RUN: not ld.lld -m elf_i386 -r -e 0 %t/alignment.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALIGNMENT
# ALIGNMENT: data alignment exceeds 16 bytes

# RUN: llvm-mc -triple=i386 -filetype=obj %t/narrow-size.s -o %t/narrow-size.o
# RUN: not ld.lld -m elf_i386 -r %t/narrow-size.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=NARROW-SIZE
# RUN: not ld.lld -m elf_i386 --gc-sections -e 0 %t/narrow-size.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=NARROW-SIZE
# NARROW-SIZE: protected huge narrow objects may not exceed 32767 bytes

# RUN: llvm-mc -triple=i386 -filetype=obj %t/far-size.s -o %t/far-size.o
# RUN: not ld.lld -m elf_i386 -T %t/layout.ld -e 0 %t/far-size.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=FAR-SIZE
# FAR-SIZE: AS1 object must fit 32767 bytes
#--- layout.ld
SECTIONS {
 __ia16_data_base = 0x400000;
 .near 0xfe00 : { *(.near) }
 .ia16.phuge 0x40000 : { *(.ia16.phuge) }
 .data 0x70000 : { *(.data) }
 .pointers : { *(.pointers) }
 .text 0x380000 : { *(.text) }
}
#--- input.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

.code16
.text
.globl _start
_start: retw
.section .near,"aw",@progbits
.type near_array,@object
near_array: .zero 2
.size near_array,.-near_array
.data
.type word,@object
word: .short 9
.size word,.-word
.type arena,@object
arena: .zero 131104
.size arena,.-arena
.section .pointers,"awR",@progbits
.long 65535
.reloc .-4,R_386_PHUGE32,arena
.long 131104
.reloc .-4,R_386_PHUGE32,arena
.long 1
.reloc .-4,R_386_PHUGE32,near_array
.long 0
.reloc .-4,R_386_PFAR32,word
.short 0
.reloc .-2,R_386_PDATASEL16,word
.short 0
.reloc .-2,R_386_PLINEARHI16,arena
# Narrow integer fields preserve their modular addends.
.byte 255
.reloc .-1,R_386_PLOW8,arena
.short 65535
.reloc .-2,R_386_PLOW16,arena
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,16,4
.asciz "IA16"
.p2align 2
.asciz "IA16-HUGE:arena"
.p2align 2

#--- missing.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2

#--- bad-addend.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 1
.reloc .-4,R_386_PHUGE_ABI,0

#--- short.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.short 0
.reloc .-2,R_386_PHUGE_ABI,0

#--- unretained.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"a",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

#--- wrong-symbol.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,foo

.data
foo: .long 0

#--- real.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,15,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:real"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

#--- old.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.5"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

#--- unknown.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:9.9"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

#--- alignment.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

.section .data,"aw"
.p2align 5
.long 0

#--- narrow-size.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

.data
.type oversized,@object
oversized: .zero 32768
.size oversized,.-oversized

#--- far-size.s
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,13,1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.6"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.section .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0

.data
.type oversized,@object
oversized: .zero 32768
.size oversized,.-oversized
.section .pointers,"awR",@progbits
.long 0
.reloc .-4,R_386_PFAR32,oversized
.section .note.ia16.abi,"",@note
.p2align 2
.long 5,20,4
.asciz "IA16"
.p2align 2
.asciz "IA16-HUGE:oversized"
.p2align 2
