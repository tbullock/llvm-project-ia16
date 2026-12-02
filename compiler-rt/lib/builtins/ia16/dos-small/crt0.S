/* DOS MZ entry for the IA-16 small model. The loader has relocated the
   immediate below to the load-module segment. DOS initially supplies DS/ES
   pointing at the PSP; establish near data before entering C. */
  .text
  .globl _start
  .type _start,@function
_start:
  cld
  movw $0, %ax
  .reloc .-2, R_386_SEG16, __ia16_near_data_base
  movw %ax, %ds
  movw $0, %ax
  .reloc .-2, R_386_SEG16, __ia16_bss_base
  movw %ax, %es
  movw $__ia16_bss_start, %di
  .reloc .-2, R_386_SUB16, __ia16_bss_base
  movw $__ia16_bss_end, %cx
  .reloc .-2, R_386_SUB16, __ia16_bss_start
  xorw %ax, %ax
  rep stosb
  callw main
  movb $0x4c, %ah
  int $0x21
  .size _start, .-_start

/* Keep the implicit near-data load segment present in compact and large
   programs even when the application has no explicit near objects. */
  .section .neardata.ia16.startup,"aw",@progbits
  .byte 0

/* Keep the near-data load segment present even when main has no globals.
   The startup's loader fixup must then refer to an allocated image segment. */
  .section .data.ia16.startup,"aw",@progbits
  .byte 0
