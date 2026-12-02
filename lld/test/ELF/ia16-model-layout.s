# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj %s -o %t.o
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-tiny.ld -o %t.tiny %t.o
# RUN: llvm-readelf -h -S -s -r %t.tiny | FileCheck %s --check-prefix=TINY
# RUN: llvm-objdump -s -j .data %t.tiny | FileCheck %s --check-prefix=TINY-DATA
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-small.ld -o %t.small %t.o
# RUN: llvm-readelf -h -S -s -r %t.small | FileCheck %s --check-prefix=SMALL
# RUN: llvm-objdump -s -j .data %t.small | FileCheck %s --check-prefix=SMALL-DATA

# TINY: Entry point address: 0x100
# TINY: .text             PROGBITS        00000100
# TINY: .data             PROGBITS        00000103
# TINY: .fardata          PROGBITS        00000105
# TINY: .bss              NOBITS          00000107
# TINY: R_386_16
# TINY: R_386_16
# TINY-NEXT: {{.*}} R_386_SUB16
# TINY: 00000000 {{.*}} __ia16_data_base
# TINY: 00000000 {{.*}} __ia16_code_base
# TINY-DATA: Contents of section .data:
# TINY-DATA: 0103 0301

# SMALL: Entry point address: 0x10
# SMALL: .rodata           PROGBITS        00000001
# SMALL: .data             PROGBITS        00000002
# SMALL: .bss              NOBITS          00000004
# SMALL: .text             PROGBITS        00000010
# SMALL: .fardata          PROGBITS        00000020
# SMALL: R_386_16
# SMALL: R_386_16
# SMALL-NEXT: {{.*}} R_386_SUB16
# SMALL: 00000020 {{.*}} __ia16_data_base
# SMALL: 00000010 {{.*}} __ia16_code_base
# SMALL-DATA: Contents of section .data:
# SMALL-DATA: 0002 0200

.section .text,"ax",@progbits
.global _start
_start:
  .byte 0x90, 0xc3
.section .rodata,"a",@progbits
  .byte 0x52
.section .data,"aw",@progbits
.global data_word
data_word:
  .short 0
  .reloc .-2, R_386_16, data_word
.section .fardata,"aw",@progbits
.global far_word
far_word:
  .short 0
  .reloc .-2, R_386_16, far_word
  .reloc .-2, R_386_SUB16, __ia16_data_base
.section .bss,"aw",@nobits
  .skip 3
