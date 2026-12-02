# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=SIZE=65535 %t/object.s -o %t.limit.o
# RUN: ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.limit %t.limit.o
# RUN: llvm-mc -triple=i386 -filetype=obj --defsym=SIZE=65536 %t/object.s -o %t.over.o
# RUN: not ld.lld -m elf_i386 -N -T %S/../../ELF/IA16/ia16-small.ld -o %t.over %t.over.o 2>&1 | FileCheck %s

# CHECK: error: {{.*}}.o: IA-16 object 'boundary' is 65536 bytes; non-huge objects may not exceed 65535 bytes

#--- object.s
.section .note.ia16.abi,"a",@note
.p2align 2
.long 5
.long 13
.long 1
.asciz "IA16"
.p2align 2
.asciz "IA16-ABI:0.3"
.p2align 2

.section .text,"ax",@progbits
.global _start
_start:
  ret

.section .fardata,"aw",@nobits
.type boundary,@object
.global boundary
boundary:
  .space SIZE
.size boundary, .-boundary
