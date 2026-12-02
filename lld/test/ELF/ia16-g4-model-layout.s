# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj %s -o %t.o
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-medium.ld -o %t.medium %t.o
# RUN: llvm-readelf -h -S -s %t.medium | FileCheck %s --check-prefix=MEDIUM
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-compact.ld -o %t.compact %t.o
# RUN: llvm-readelf -h -S -s %t.compact | FileCheck %s --check-prefix=COMPACT
# RUN: ld.lld -m elf_i386 -N --emit-relocs -T %S/../../ELF/IA16/ia16-large.ld -o %t.large %t.o
# RUN: llvm-readelf -h -S -s %t.large | FileCheck %s --check-prefix=LARGE
# RUN: ld.lld -m elf_i386 -N --emit-relocs --gc-sections -T %S/../../ELF/IA16/ia16-medium.ld -o %t.medium-gc %t.o
# RUN: llvm-readelf -S -s %t.medium-gc | FileCheck %s --check-prefix=MEDIUM-GC
# RUN: ld.lld -m elf_i386 -N --emit-relocs --gc-sections -T %S/../../ELF/IA16/ia16-compact.ld -o %t.compact-gc %t.o
# RUN: llvm-readelf -S -s %t.compact-gc | FileCheck %s --check-prefix=COMPACT-GC
# RUN: ld.lld -m elf_i386 -N --emit-relocs --gc-sections -T %S/../../ELF/IA16/ia16-large.ld -o %t.large-gc %t.o
# RUN: llvm-readelf -S -s %t.large-gc | FileCheck %s --check-prefix=LARGE-GC

# MEDIUM: Entry point address: 0x10
# MEDIUM: .neardata         PROGBITS        00000001
# MEDIUM: .data             PROGBITS        00000003
# MEDIUM: .bss              NOBITS          00000005
# MEDIUM: .stack            NOBITS          00000008
# MEDIUM: .text             PROGBITS        00000010
# MEDIUM: .fartext          PROGBITS        00000020
# MEDIUM: .fardata          PROGBITS        00000030
# MEDIUM: 00000010 {{.*}} __ia16_code_base
# MEDIUM: 00000020 {{.*}} __ia16_far_code_base
# MEDIUM: 00000030 {{.*}} __ia16_data_base

# COMPACT: Entry point address: 0x10
# COMPACT: .neardata         PROGBITS        00000001
# COMPACT: .text             PROGBITS        00000010
# COMPACT: .stack            NOBITS          00000020
# COMPACT: .data             PROGBITS        00000030
# COMPACT: .bss              NOBITS          00000032
# COMPACT: .fardata          PROGBITS        00000040
# COMPACT: 00000010 {{.*}} __ia16_code_base
# COMPACT: 00000020 {{.*}} __ia16_stack_base
# COMPACT: 00000030 {{.*}} __ia16_data_base
# COMPACT: 00000040 {{.*}} __ia16_far_data_base

# LARGE: Entry point address: 0x10
# LARGE: .neardata         PROGBITS        00000001
# LARGE: .text             PROGBITS        00000010
# LARGE: .fartext          PROGBITS        00000020
# LARGE: .stack            NOBITS          00000030
# LARGE: .data             PROGBITS        00000040
# LARGE: .bss              NOBITS          00000042
# LARGE: .fardata          PROGBITS        00000050
# LARGE: 00000010 {{.*}} __ia16_code_base
# LARGE: 00000020 {{.*}} __ia16_far_code_base
# LARGE: 00000030 {{.*}} __ia16_stack_base
# LARGE: 00000040 {{.*}} __ia16_data_base
# LARGE: 00000050 {{.*}} __ia16_far_data_base

# MEDIUM-GC: .neardata         PROGBITS        00000001
# MEDIUM-GC: .data             PROGBITS        00000003
# MEDIUM-GC: .bss              NOBITS          00000005
# MEDIUM-GC: .stack            NOBITS          00000008
# MEDIUM-GC: .text             PROGBITS        00000010
# MEDIUM-GC: .fartext          PROGBITS        00000020
# MEDIUM-GC: .fardata          PROGBITS        00000030
# COMPACT-GC: .neardata         PROGBITS        00000001
# COMPACT-GC: .text             PROGBITS        00000010
# COMPACT-GC: .stack            NOBITS          00000020
# COMPACT-GC: .data             PROGBITS        00000030
# COMPACT-GC: .bss              NOBITS          00000032
# COMPACT-GC: .fardata          PROGBITS        00000040
# LARGE-GC: .neardata         PROGBITS        00000001
# LARGE-GC: .text             PROGBITS        00000010
# LARGE-GC: .fartext          PROGBITS        00000020
# LARGE-GC: .stack            NOBITS          00000030
# LARGE-GC: .data             PROGBITS        00000040
# LARGE-GC: .bss              NOBITS          00000042
# LARGE-GC: .fardata          PROGBITS        00000050

.section .neardata,"aw",@progbits
near_word:
  .short 0x1111
.section .data,"aw",@progbits
data_word:
  .short 0x2222
.section .bss,"aw",@nobits
bss_word:
  .space 2
.section .stack,"aw",@nobits
stack_word:
  .space 4
.section .text,"ax",@progbits
.global _start
_start:
  .short 0
  .reloc .-2, R_386_16, near_word
  .short 0
  .reloc .-2, R_386_16, data_word
  .short 0
  .reloc .-2, R_386_16, bss_word
  .short 0
  .reloc .-2, R_386_16, stack_word
  .short 0
  .reloc .-2, R_386_16, far_function
  .short 0
  .reloc .-2, R_386_16, far_word
  nop
  ret
.section .fartext,"ax",@progbits
.global far_function
far_function:
  nop
  lret
.section .fardata,"aw",@progbits
far_word:
  .short 0x3333
