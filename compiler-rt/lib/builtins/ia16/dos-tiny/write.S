/* cdecl DOS handle write: int write(int, const void *, unsigned). */
  .text
  .globl write
  .type write,@function
write:
  pushw %bp
  movw %sp, %bp
  movw 4(%bp), %bx
  movw 6(%bp), %dx
  movw 8(%bp), %cx
  movw $0x4000, %ax
  int $0x21
  jnc .Ldone
  movw $-1, %ax
.Ldone:
  popw %bp
  retw
  .size write, .-write
