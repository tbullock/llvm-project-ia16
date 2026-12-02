/* DOS COM entry for the IA-16 tiny model. DOS enters at CS:0100 with
   CS=DS=ES=SS. Clear the non-file-backed BSS before calling C main. */
  .text
  .globl _start
  .type _start,@function
_start:
  cld
  movw $__ia16_bss_start, %di
  movw $__ia16_bss_end, %cx
  subw %di, %cx
  xorw %ax, %ax
  rep stosb
  callw main
  /* DOS AH=4Ch terminates and reports the low byte of main's return. */
  movb $0x4c, %ah
  int $0x21
  .size _start, .-_start
