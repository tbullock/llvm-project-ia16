# REQUIRES: x86

# RUN: rm -rf %t && split-file %s %t
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/good.s -o %t/good.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/real.s -o %t/real.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/off-alone.s -o %t/off-alone.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/sel-alone.s -o %t/sel-alone.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/sel-addend.s -o %t/sel-addend.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/overflow.s -o %t/overflow.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/high-addend.s -o %t/high-addend.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/max-addend.s -o %t/max-addend.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/bad-field.s -o %t/bad-field.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/nonalloc-off.s -o %t/nonalloc-off.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/nonalloc-sel.s -o %t/nonalloc-sel.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/cumulative.s -o %t/cumulative.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/cumulative-sel.s -o %t/cumulative-sel.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/tombstone-sel.s -o %t/tombstone-sel.o
# RUN: llvm-mc -filetype=obj -triple=i386 -I %t %t/unmarked.s -o %t/unmarked.o
# RUN: yaml2obj %t/nobits-off.yaml -o %t/nobits-off.o
# RUN: yaml2obj %t/nobits-sel.yaml -o %t/nobits-sel.o

## A protected far pointer is descriptor offset plus selector, not a real-mode
## paragraph.  The OFF16 addend affects only the descriptor offset.
# RUN: ld.lld -m elf_i386 --entry=0 --defsym=target=0x00181234 \
# RUN:   -o %t/good %t/good.o
# RUN: llvm-objdump -s -j .data %t/good | FileCheck %s --check-prefix=GOOD
# RUN: llvm-readelf -n %t/good | FileCheck %s --check-prefix=NOTE
# GOOD: Contents of section .data:
# GOOD-NEXT: {{.*}} 39121800
# NOTE: Displaying notes found in: .note.ia16.mode
# NOTE: IA16
# NOTE: description data: 49 41 31 36 2d 4d 4f 44 45 3a 70 72 6f 74 65 63 74 65 64 00
# RUN: ld.lld -m elf_i386 --entry=0 --defsym=target=0x00180000 \
# RUN:   -o %t/high-addend %t/high-addend.o
# RUN: llvm-objdump -s -j .data %t/high-addend | FileCheck %s --check-prefix=HIGH-ADDEND
# HIGH-ADDEND: Contents of section .data:
# HIGH-ADDEND-NEXT: {{.*}} 00801800
# RUN: ld.lld -m elf_i386 --entry=0 --defsym=target=0x00180000 \
# RUN:   -o %t/max-addend %t/max-addend.o
# RUN: llvm-objdump -s -j .data %t/max-addend | FileCheck %s --check-prefix=MAX-ADDEND
# MAX-ADDEND: Contents of section .data:
# MAX-ADDEND-NEXT: {{.*}} ffff1800

## Selector relocations are valid only when the output has explicit protected
## identity.  Standalone offset and selector materialization are valid because
## optimized code can use either half without constructing a stored pointer.
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=target=0x00181234 \
# RUN:   -o /dev/null %t/real.o 2>&1 | FileCheck %s --check-prefix=REAL
# REAL: relocation R_386_OFF16 requires explicitly protected IA-16 output
# RUN: not ld.lld -r -m elf_i386 -o /dev/null %t/real.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=REAL-R
# REAL-R-DAG: relocation R_386_OFF16 requires explicitly protected IA-16 output
# REAL-R-DAG: relocation R_386_SEL16 requires explicitly protected IA-16 output
# RUN: not ld.lld -r -m elf_i386 -o /dev/null %t/unmarked.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=UNMARKED-R
# UNMARKED-R-DAG: relocation R_386_OFF16 requires explicitly protected IA-16 output
# UNMARKED-R-DAG: relocation R_386_SEL16 requires explicitly protected IA-16 output
# RUN: ld.lld -m elf_i386 --entry=0 --defsym=target=0x00181234 \
# RUN:   -o %t/off-alone %t/off-alone.o
# RUN: llvm-objdump -s -j .data %t/off-alone | FileCheck %s --check-prefix=OFF-ALONE
# OFF-ALONE: Contents of section .data:
# OFF-ALONE-NEXT: {{.*}} 3412
# RUN: ld.lld -m elf_i386 --entry=0 --defsym=target=0x00181234 \
# RUN:   -o %t/sel-alone %t/sel-alone.o
# RUN: llvm-objdump -s -j .data %t/sel-alone | FileCheck %s --check-prefix=SEL-ALONE
# SEL-ALONE: Contents of section .data:
# SEL-ALONE-NEXT: {{.*}} 1800

## The selector field never carries an addend, while the offset must remain
## inside its 64 KiB descriptor.
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=target=0x00181234 \
# RUN:   -o /dev/null %t/sel-addend.o 2>&1 | FileCheck %s --check-prefix=SEL-ADDEND
# SEL-ADDEND: relocation R_386_SEL16 requires a zero field addend
# RUN: not ld.lld -r -m elf_i386 -o /dev/null %t/sel-addend.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=SEL-ADDEND
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=target=0x0018ffff \
# RUN:   -o /dev/null %t/overflow.o 2>&1 | FileCheck %s --check-prefix=OVERFLOW
# OVERFLOW: relocation R_386_OFF16 out of range: 65536 is not in [0, 65535]
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=target=0x00181234 \
# RUN:   -o /dev/null %t/bad-field.o 2>&1 | FileCheck %s --check-prefix=BAD-FIELD
# BAD-FIELD: relocation R_386_OFF16 requires a 2-byte field, but the section has 0 bytes available
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=target=0x0018ffff \
# RUN:   -o /dev/null %t/nonalloc-off.o 2>&1 | FileCheck %s --check-prefix=NONALLOC-OFF
# NONALLOC-OFF: relocation R_386_OFF16 out of range: 65536 is not in [0, 65535]
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=target=0x0018ffff \
# RUN:   -o /dev/null %t/nonalloc-sel.o 2>&1 | FileCheck %s --check-prefix=NONALLOC-SEL
# NONALLOC-SEL: relocation R_386_SEL16 requires a zero field addend
# RUN: ld.lld -m elf_i386 --entry=0 --defsym=first=5 \
# RUN:   --defsym=second=0x00180010 -o %t/cumulative %t/cumulative.o
# RUN: llvm-objdump -s -j .data -j .debug_ia16 %t/cumulative | \
# RUN:   FileCheck %s --check-prefix=CUMULATIVE
# CUMULATIVE: Contents of section .data:
# CUMULATIVE-NEXT: {{.*}} 1500
# CUMULATIVE: Contents of section .debug_ia16:
# CUMULATIVE-NEXT: {{.*}} 1500
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=first=1 \
# RUN:   --defsym=second=0x00180010 -o /dev/null %t/cumulative-sel.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=CUMULATIVE-SEL
# CUMULATIVE-SEL-DAG: relocation R_386_SEL16 requires a zero field addend
# RUN: not ld.lld -m elf_i386 --entry=0 -o /dev/null %t/tombstone-sel.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=TOMBSTONE-SEL
# RUN: not ld.lld -m elf_i386 --entry=0 --gc-sections -o /dev/null \
# RUN:   %t/tombstone-sel.o 2>&1 | FileCheck %s --check-prefix=TOMBSTONE-SEL
# TOMBSTONE-SEL: relocation R_386_SEL16 requires a zero field addend

## ELF REL relocations cannot obtain an implicit addend from SHT_NOBITS.  The
## linker must diagnose this before either final or relocatable linking reads
## the absent section buffer.
# RUN: not ld.lld -m elf_i386 --entry=0 -o /dev/null %t/nobits-off.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOBITS-OFF
# RUN: not ld.lld -r -m elf_i386 -o /dev/null %t/nobits-off.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOBITS-OFF
# NOBITS-OFF: relocation R_386_OFF16 requires an initialized field and cannot be used in an SHT_NOBITS section
# RUN: not ld.lld -m elf_i386 --entry=0 -o /dev/null %t/nobits-sel.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOBITS-SEL
# RUN: not ld.lld -r -m elf_i386 -o /dev/null %t/nobits-sel.o 2>&1 | \
# RUN:   FileCheck %s --check-prefix=NOBITS-SEL
# NOBITS-SEL: relocation R_386_SEL16 requires an initialized field and cannot be used in an SHT_NOBITS section

#--- good.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 5
.reloc .-2, R_386_OFF16, target
.short 0
.reloc .-2, R_386_SEL16, target

#--- real.s
.section .note.ia16.mode,"",@note
.p2align 2
.long 5
.long 15
.long 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:real"
.p2align 2
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_OFF16, target
.short 0
.reloc .-2, R_386_SEL16, target

#--- off-alone.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_OFF16, target

#--- unmarked.s
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_OFF16, target
.short 0
.reloc .-2, R_386_SEL16, target

#--- sel-alone.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_SEL16, target

#--- sel-addend.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_OFF16, target
.short 1
.reloc .-2, R_386_SEL16, target

#--- bad-field.s
.include "protected-note.inc"
.section .data,"a",@progbits
.byte 0
.reloc ., R_386_OFF16, target

#--- overflow.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 1
.reloc .-2, R_386_OFF16, target
.short 0
.reloc .-2, R_386_SEL16, target

#--- nonalloc-off.s
.include "protected-note.inc"
.section .debug_ia16_off,"",@progbits
.short 1
.reloc .-2, R_386_OFF16, target

#--- nonalloc-sel.s
.include "protected-note.inc"
.section .debug_ia16_sel,"",@progbits
.short 1
.reloc .-2, R_386_SEL16, target

#--- high-addend.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 0x8000
.reloc .-2, R_386_OFF16, target
.short 0
.reloc .-2, R_386_SEL16, target

#--- cumulative.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_16, first
.reloc .-2, R_386_OFF16, second
.section .debug_ia16,"",@progbits
.short 0
.reloc .-2, R_386_16, first
.reloc .-2, R_386_OFF16, second

#--- cumulative-sel.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_16, first
.reloc .-2, R_386_SEL16, second
.section .debug_ia16,"",@progbits
.short 0
.reloc .-2, R_386_16, first
.reloc .-2, R_386_SEL16, second

#--- max-addend.s
.include "protected-note.inc"
.section .data,"a",@progbits
.short 0xffff
.reloc .-2, R_386_OFF16, target
.short 0
.reloc .-2, R_386_SEL16, target

#--- tombstone-sel.s
.include "protected-note.inc"
.section .text.dead,"ax",@progbits
.globl discarded_target
discarded_target:
.byte 0x90
.section .debug_ia16,"",@progbits
.short 1
.reloc .-2, R_386_SEL16, discarded_target

#--- protected-note.inc
.section .note.ia16.mode,"",@note
.p2align 2
.long 5
.long 20
.long 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2

#--- nobits-off.yaml
--- !ELF
FileHeader:
  Class: ELFCLASS32
  Data: ELFDATA2LSB
  Type: ET_REL
  Machine: EM_386
Sections:
  - Name: .note.ia16.mode
    Type: SHT_NOTE
    AddressAlign: 4
    Content: "0500000014000000020000004941313600000000494131362d4d4f44453a70726f74656374656400"
  - Name: .bss
    Type: SHT_NOBITS
    Flags: [ SHF_ALLOC, SHF_WRITE ]
    Size: 2
  - Name: .rel.bss
    Type: SHT_REL
    Link: .symtab
    Info: .bss
    Relocations:
      - Offset: 0
        Symbol: target
        Type: R_386_OFF16
Symbols:
  - Name: target
    Index: SHN_ABS
    Value: 0x00180000

#--- nobits-sel.yaml
--- !ELF
FileHeader:
  Class: ELFCLASS32
  Data: ELFDATA2LSB
  Type: ET_REL
  Machine: EM_386
Sections:
  - Name: .note.ia16.mode
    Type: SHT_NOTE
    AddressAlign: 4
    Content: "0500000014000000020000004941313600000000494131362d4d4f44453a70726f74656374656400"
  - Name: .bss
    Type: SHT_NOBITS
    Flags: [ SHF_ALLOC, SHF_WRITE ]
    Size: 2
  - Name: .rel.bss
    Type: SHT_REL
    Link: .symtab
    Info: .bss
    Relocations:
      - Offset: 0
        Symbol: target
        Type: R_386_SEL16
Symbols:
  - Name: target
    Index: SHN_ABS
    Value: 0x00180000
