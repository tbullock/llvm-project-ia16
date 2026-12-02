# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj %t/use.s -o %t/use.o
# RUN: llvm-mc -triple=i386 -filetype=obj %t/define.s -o %t/define.o
# RUN: ld.lld -m elf_i386 -T %t/layout.ld -e 0 %t/use.o %t/define.o -o %t/direct
# RUN: llvm-objdump -s -j .pointers %t/direct | FileCheck %s
# RUN: ld.lld -m elf_i386 -r %t/use.o -o %t/partial.o
# RUN: ld.lld -m elf_i386 -r %t/partial.o %t/define.o -o %t/partial2.o
# RUN: ld.lld -m elf_i386 -T %t/layout.ld -e 0 %t/partial2.o -o %t/frompartial
# RUN: llvm-objdump -s -j .pointers %t/frompartial | FileCheck %s
# CHECK: Contents of section .pointers:
# CHECK-NEXT: {{.*}}2121003f 3f00
#--- layout.ld
SECTIONS {
 .pointers 0x100 : { *(.pointers) }
 .ia16.phuge 0x40000 : { *(.ia16.phuge) }
 .common 0x70020 : { *(COMMON) }
 .external 0x70040 : { *(.external) }
}
#--- use.s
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
.long 0
.reloc .-4,R_386_PHUGE_ABI,0
.section .pointers,"aw",@progbits
.byte 1
.reloc .-1,R_386_PLOW8,common_data
.short 1
.reloc .-2,R_386_PLOW16,common_data
.byte 255
.reloc .-1,R_386_PLOW8,external_data
.short 65535
.reloc .-2,R_386_PLOW16,external_data
#--- define.s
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
.long 0
.reloc .-4,R_386_PHUGE_ABI,0
.comm common_data,8,2
.section .external,"aw",@progbits
.globl external_data
.type external_data,@object
external_data: .zero 8
.size external_data,.-external_data
