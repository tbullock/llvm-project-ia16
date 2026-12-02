# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj %t/good.s -o %t/good.o
# RUN: llvm-mc -triple=i386 -filetype=obj %t/protected.s -o %t/protected.o
# RUN: not ld.lld -m elf_i386 %t/good.o %t/protected.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=PROTECTED
# RUN: llvm-mc -triple=i386 -filetype=obj %t/truncated.s -o %t/truncated.o
# RUN: not ld.lld -m elf_i386 -r %t/truncated.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=TRUNCATED
# RUN: yaml2obj %t/nobits.yaml -o %t/nobits.o
# RUN: not ld.lld -m elf_i386 -r %t/nobits.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=NOBITS
# RUN: llvm-mc -triple=i386 -filetype=obj %t/addend.s -o %t/addend.o
# RUN: not ld.lld -m elf_i386 -r %t/addend.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ADDEND
# RUN: llvm-mc -triple=i386 -filetype=obj %t/data.s -o %t/data.o
# RUN: not ld.lld -m elf_i386 %t/data.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=DATA
# RUN: llvm-mc -triple=i386 -filetype=obj %t/overflow.s -o %t/overflow.o
# RUN: not ld.lld -m elf_i386 -T %t/overflow.ld %t/overflow.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=OVERFLOW

# PROTECTED-DAG: relocation R_386_CODEOFF16 is invalid in IA-16 protected-mode output
# PROTECTED-DAG: relocation R_386_CODESEG16 is invalid in IA-16 protected-mode output
# TRUNCATED: relocation R_386_CODESEG16 requires a 2-byte field, but the section has 1 bytes available
# NOBITS: relocation R_386_CODEOFF16 requires an initialized field and cannot be used in an SHT_NOBITS section
# ADDEND: relocation R_386_CODESEG16 requires a zero field addend
# DATA: relocation R_386_CODEOFF16 requires a symbol in an executable output section
# OVERFLOW: relocation R_386_CODEOFF16 out of range: 65536 is not in [0, 65535]

#--- good.s
.text
.globl _start
_start: ret
.data
.short 0
.reloc .-2, R_386_CODEOFF16, _start
.short 0
.reloc .-2, R_386_CODESEG16, _start

#--- protected.s
.section .note.ia16.mode,"",@note
.p2align 2
.long 5, 20, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2

#--- truncated.s
.text
.globl _start
_start: ret
.data
.byte 0
.reloc .-1, R_386_CODESEG16, _start

#--- nobits.yaml
--- !ELF
FileHeader:
  Class: ELFCLASS32
  Data: ELFDATA2LSB
  Type: ET_REL
  Machine: EM_386
Sections:
  - Name: .text
    Type: SHT_PROGBITS
    Flags: [ SHF_ALLOC, SHF_EXECINSTR ]
    Content: C3
  - Name: .bss
    Type: SHT_NOBITS
    Flags: [ SHF_ALLOC, SHF_WRITE ]
    Size: 2
  - Name: .rel.bss
    Type: SHT_REL
    Info: .bss
    Relocations:
      - Offset: 0
        Type: R_386_CODEOFF16
        Symbol: _start
Symbols:
  - Name: _start
    Type: STT_FUNC
    Section: .text
    Binding: STB_GLOBAL

#--- addend.s
.text
.globl _start
_start: ret
.data
.short 1
.reloc .-2, R_386_CODESEG16, _start

#--- data.s
.text
.globl _start
_start: ret
.data
target: .short 0
.short 0
.reloc .-2, R_386_CODEOFF16, target

#--- overflow.s
.text
.globl _start
_start:
.space 65535
high: ret
.data
.short 1
.reloc .-2, R_386_CODEOFF16, high

#--- overflow.ld
SECTIONS { . = 0; .text : { *(.text) } .data : { *(.data) } }
