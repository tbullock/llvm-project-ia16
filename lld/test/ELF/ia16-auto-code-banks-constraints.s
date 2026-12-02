# REQUIRES: x86
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=PC8=1 %s -o %t.pc8.o
# RUN: ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.pc8.o -o %t.pc8
# RUN: llvm-readelf -s -x .ia16.code.0002 %t.pc8 | FileCheck %s --check-prefixes=PC,PC8
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=PC16=1 %s -o %t.pc16.o
# RUN: ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.pc16.o -o %t.pc16
# RUN: llvm-readelf -s -x .ia16.code.0002 %t.pc16 | FileCheck %s --check-prefixes=PC,PC16
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=AS4=1 %s -o %t.as4.o
# RUN: ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t.as4.o -o %t.as4
# RUN: llvm-readelf -s -x .text %t.as4 | FileCheck %s --check-prefix=AS4
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=SELECTOR=1 %s -o %t.selector.o
# RUN: echo 'ENTRY(_start) SECTIONS { . = 16; __ia16_code_base = .; .text : { KEEP(*(.text.kept)) *(.text) *(.text.*) } __ia16_auto_code_bank_pool_medium = .; . = ALIGN(16); __ia16_far_code_base = .; .fartext : { *(.fartext .fartext.*) } }' > %t.keep.ld
# RUN: ld.lld -N --ia16-auto-code-banks -T %t.keep.ld %t.selector.o -o %t.keep
# RUN: llvm-readelf -s %t.keep | FileCheck %s --check-prefix=PIN
# RUN: echo 'ENTRY(_start) SECTIONS { . = 16; __ia16_code_base = .; .text : { *(.text.kept) *(.text) *(.text.*) } __ia16_auto_code_bank_pool_medium = .; . = ALIGN(16); __ia16_far_code_base = .; .fartext : { *(.fartext .fartext.*) } }' > %t.exact.ld
# RUN: ld.lld -N --ia16-auto-code-banks -T %t.exact.ld %t.selector.o -o %t.exact
# RUN: llvm-readelf -s %t.exact | FileCheck %s --check-prefix=PIN

# Without the near component, first-fit would put left at the end of bank 1
# and right at the start of bank 2, only 22 bytes apart. Both numerical PC8 and
# PC16 displacements fit, but CS would be wrong. Union places both in bank 2.
# PC-DAG: 0001ffa0 64 FUNC GLOBAL DEFAULT {{.*}} left
# PC-DAG: 0001ffe0 64 FUNC GLOBAL DEFAULT {{.*}} right
# PC8: 0x0001ffd0 cccccccc cccccccc cccccccc cccceb00
# PC16: 0x0001ffd0 cccccccc cccccccc cccccccc cce90000
# Executable AS4 with a section-symbol +1 addend pins both 64-byte functions
# before the 65450-byte payload is packed, forcing that payload into bank 1.
# AS4-DAG: 00000011 64 FUNC GLOBAL DEFAULT {{.*}} left
# AS4-DAG: 00000051 64 FUNC GLOBAL DEFAULT {{.*}} right
# AS4-DAG: 000000a0 65450 FUNC GLOBAL DEFAULT {{.*}} filler
# AS4: 0x00000010 cb4200cc
# KEEP and an exact section selector both preserve the original order ahead
# of the pinned entry section, even though that order differs from input order.
# PIN-DAG: 00000010 {{.*}} kept
# PIN-DAG: 00000050 {{.*}} _start

.section .text,"ax",@progbits
.globl _start
_start:
  lret
.ifdef PC8
  .fill 65499, 1, 0xcc
.endif
.ifdef PC16
  .fill 65499, 1, 0xcc
.endif

.section .text.filler,"ax",@progbits
.globl filler
.type filler,@function
filler:
  .fill 65450, 1, 0xcb
.size filler, .-filler

.section .text.left,"ax",@progbits
.globl left
.type left,@function
left:
.ifdef PC8
  .fill 62, 1, 0xcc
  .byte 0xeb, -1
  .reloc .-1, R_386_PC8, right
.else
.ifdef PC16
  .fill 61, 1, 0xcc
  .byte 0xe9
  .short -2
  .reloc .-2, R_386_PC16, right
.else
.ifdef AS4
  .short 1
  .reloc .-2, R_386_16, .text.right
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .fill 62, 1, 0xcc
.else
  .fill 64, 1, 0xcc
.endif
.endif
.endif
.size left, .-left

.section .text.right,"ax",@progbits
.globl right
.type right,@function
right:
  .fill 64, 1, 0xcb
.size right, .-right

.ifdef SELECTOR
.section .text.kept,"ax",@progbits
.globl kept
kept:
  .fill 64, 1, 0xcc
.endif

.section .note.ia16.abi,"",@note
.p2align 2
.long 5, 13, 1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.5"
.p2align 2
.section .note.ia16.mode,"",@note
.p2align 2
.long 5, 15, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:real"
.p2align 2
