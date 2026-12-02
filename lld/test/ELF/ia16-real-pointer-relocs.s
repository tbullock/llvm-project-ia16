# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj %t/good.s -o %t/good.o
# RUN: ld.lld -m elf_i386 --defsym=base=0x20000 --defsym=later=0x20020 --emit-relocs -o %t/good %t/good.o
# RUN: llvm-objdump -s -j .data -j .debug_ptr %t/good | FileCheck %s --check-prefix=DATA
# RUN: ld.lld -m elf_i386 -r -o %t/partial %t/good.o
# RUN: ld.lld -m elf_i386 --defsym=base=0x20000 --defsym=later=0x20020 --emit-relocs -o %t/from-partial %t/partial
# RUN: llvm-objdump -s -j .data -j .debug_ptr %t/from-partial | FileCheck %s --check-prefix=DATA
# RUN: llvm-mc -triple=i386 -filetype=obj %t/protected.s -o %t/protected.o
# RUN: not ld.lld -m elf_i386 %t/protected.o --defsym=base=0x20000 --defsym=later=0x20020 -o /dev/null %t/good.o 2>&1 | FileCheck %s --check-prefix=PROTECTED
# RUN: llvm-mc -triple=i386 -filetype=obj %t/far-overflow.s -o %t/far.o
# RUN: not ld.lld -m elf_i386 --defsym=base=0x20000 -o /dev/null %t/far.o 2>&1 | FileCheck %s --check-prefix=FAR
# RUN: llvm-mc -triple=i386 -filetype=obj %t/huge-overflow.s -o %t/huge.o
# RUN: not ld.lld -m elf_i386 --defsym=base=0xffff0 -o /dev/null %t/huge.o 2>&1 | FileCheck %s --check-prefix=HUGE
# RUN: llvm-mc -triple=i386 -filetype=obj %t/truncated.s -o %t/truncated.o
# RUN: not ld.lld -m elf_i386 --defsym=base=0x20000 -o /dev/null %t/truncated.o 2>&1 | FileCheck %s --check-prefix=TRUNCATED
# RUN: llvm-mc -triple=i386 -filetype=obj %t/section-prefix.s -o %t/prefix.o
# RUN: llvm-mc -triple=i386 -filetype=obj %t/section-pointers.s -o %t/sections.o
# RUN: ld.lld -m elf_i386 -r -o %t/sections-partial %t/prefix.o %t/sections.o
# RUN: ld.lld -m elf_i386 -r -o %t/sections-twice %t/prefix.o %t/sections-partial
# RUN: llvm-objdump -s -j .data -j .debug_ptr %t/sections-twice | FileCheck %s --check-prefix=RAW
# RUN: ld.lld -m elf_i386 -T %t/sections.ld -o %t/sections-final %t/sections-twice
# RUN: llvm-objdump -s -j .data -j .debug_ptr %t/sections-final | FileCheck %s --check-prefix=SECTIONS
# RUN: ld.lld -m elf_i386 -T %t/sections.ld -o %t/sections-direct %t/prefix.o %t/prefix.o %t/sections.o
# RUN: llvm-objdump -s -j .data -j .debug_ptr %t/sections-direct | FileCheck %s --check-prefix=SECTIONS
# RAW: Contents of section .data:
# RAW-NEXT: {{.*}} feff0000 01000200
# RAW: Contents of section .debug_ptr:
# RAW-NEXT: {{.*}} feff0000 01000200
# SECTIONS: Contents of section .data:
# SECTIONS-NEXT: {{.*}} feff0420 01000440
# SECTIONS: Contents of section .debug_ptr:
# SECTIONS-NEXT: {{.*}} feff0420 01000440
# DATA: Contents of section .data:
# DATA-NEXT: {{.*}} feff0020 01000040 0f000020
# DATA: Contents of section .debug_ptr:
# DATA-NEXT: {{.*}} feff0020 01000040
# PROTECTED: relocation R_386_FAR32 is invalid in IA-16 protected-mode output
# PROTECTED: relocation R_386_HUGE32 is invalid in IA-16 protected-mode output
# FAR: relocation R_386_FAR32 out of range: 65536
# HUGE: relocation R_386_HUGE32 out of range: 1048576
# TRUNCATED: relocation R_386_HUGE32 requires a 4-byte field, but the section has 2 bytes available

#--- good.s
.globl _start
.text
_start: ret
.data
.long 65534
.reloc .-4, R_386_FAR32, base
.long 131073
.reloc .-4, R_386_HUGE32, base
.long -17
.reloc .-4, R_386_HUGE32, later
.section .debug_ptr,"",@progbits
.long 65534
.reloc .-4, R_386_FAR32, base
.long 131073
.reloc .-4, R_386_HUGE32, base
#--- far-overflow.s
.globl _start
.text
_start: ret
.data
.long 65536
.reloc .-4, R_386_FAR32, base
#--- huge-overflow.s
.globl _start
.text
_start: ret
.data
.long 16
.reloc .-4, R_386_HUGE32, base
#--- truncated.s
.globl _start
.text
_start: ret
.data
.short 0
.reloc .-2, R_386_HUGE32, base

#--- protected.s
.section .note.ia16.mode,"",@note
.p2align 2
.long 5, 20, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2

#--- section-prefix.s
.section .storage,"aw",@progbits
.space 32
#--- section-pointers.s
.section .storage,"aw",@progbits
.space 32
.data
.long 65534
.reloc .-4, R_386_FAR32, .storage
.long 131073
.reloc .-4, R_386_HUGE32, .storage
.section .debug_ptr,"",@progbits
.long 65534
.reloc .-4, R_386_FAR32, .storage
.long 131073
.reloc .-4, R_386_HUGE32, .storage
#--- sections.ld
SECTIONS {
 .data 0x1000 : { *(.data) }
 .storage 0x20000 : { *(.storage) }
}
