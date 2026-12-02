# REQUIRES: x86
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/compiler.s -o %t/compiler.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/legacy.s -o %t/legacy.o
# RUN: ld.lld -N --ia16-auto-code-banks '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=medium' -T %S/../../ELF/IA16/ia16-medium.ld %t/legacy.o %t/compiler.o -o %t/explicit
# RUN: llvm-readelf -SW -s -x .text %t/explicit | FileCheck %s --check-prefix=PIN
# RUN: ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/legacy.o %t/compiler.o -o %t/identity
# RUN: cmp %t/explicit %t/identity
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t --defsym=NORT=1 %t/legacy.s -o %t/no-runtime.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/no-runtime.o %t/compiler.o -o %t/bad 2>&1 | FileCheck %s --check-prefix=IDENTITY
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t --defsym=NOABI=1 --defsym=NORT=1 %t/legacy.s -o %t/non-ia16.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/non-ia16.o %t/compiler.o -o %t/bad 2>&1 | FileCheck %s --check-prefix=IDENTITY
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t --defsym=NOABI=1 %t/legacy.s -o %t/runtime-only.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/runtime-only.o %t/compiler.o -o %t/bad 2>&1 | FileCheck %s --check-prefix=IDENTITY
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t --defsym=PROTECTED=1 %t/legacy.s -o %t/protected.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/protected.o %t/compiler.o -o %t/bad 2>&1 | FileCheck %s --check-prefix=PROTECTED
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t --defsym=OLDABI=1 %t/legacy.s -o %t/old-abi.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/old-abi.o %t/compiler.o -o %t/bad 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t --defsym=WRONGMODEL=1 %t/legacy.s -o %t/wrong-model.o
# RUN: not ld.lld -N --ia16-auto-code-banks -T %S/../../ELF/IA16/ia16-medium.ld %t/wrong-model.o %t/compiler.o -o %t/bad 2>&1 | FileCheck %s --check-prefix=RUNTIME

# All executable inputs in the mode-less object stay primary, including a
# compiler-shaped helper and opaque handwritten content without STT_FUNC.
# Their 148-byte reservation forces the ordinary 65500-byte function to bank 1.
# PIN: .ia16.code.0001 {{.*}} 000000b0
# PIN-DAG: 00000010 104 FUNC GLOBAL DEFAULT {{.*}} _start
# PIN-DAG: 00000078 22 FUNC GLOBAL DEFAULT {{.*}} helper
# PIN-DAG: 0000008e 0 NOTYPE GLOBAL DEFAULT {{.*}} opaque
# PIN-DAG: 000000b0 65500 FUNC GLOBAL DEFAULT {{.*}} payload
# PIN: 0x00000010 9a00000b 00cbcbcb
# IDENTITY: requires IA-16 ABI and real-mode notes on every object, or a matching DOS runtime identity with executable sections pinned
# PROTECTED: IA-16 real mode is incompatible with
# ABI: IA-16 ABI IA16-ABI:0.5 is incompatible with
# RUNTIME: IA-16 runtime {{.*}}model=medium is incompatible with

#--- legacy.s
.include "notes.inc"
.ifdef PROTECTED
.section .note.ia16.mode,"",@note
.p2align 2
.long 5, 20, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
.endif
.section .text,"ax",@progbits
.globl _start
.type _start,@function
_start:
  .byte 0x9a
  .short 0
  .reloc .-2, R_386_16, payload
  .reloc .-2, R_386_SUB16, __ia16_code_base
  .short 0
  .reloc .-2, R_386_SEG16, __ia16_code_base
  .fill 99, 1, 0xcb
.size _start, .-_start
.section .text.helper,"ax",@progbits
.globl helper
.type helper,@function
helper:
  .fill 22, 1, 0xcb
.size helper, .-helper
.section .text.opaque,"ax",@progbits
.globl opaque
opaque:
  .fill 22, 1, 0xcb

#--- compiler.s
.include "notes.inc"
.section .note.ia16.mode,"",@note
.p2align 2
.long 5, 15, 2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:real"
.p2align 2
.section .text.payload,"ax",@progbits
.globl payload
.type payload,@function
payload:
  .fill 65500, 1, 0xcb
.size payload, .-payload

#--- notes.inc
.ifndef NOABI
.section .note.ia16.abi,"",@note
.p2align 2
.long 5, 13, 1
.asciz "IA16"
.p2align 2
.ifdef OLDABI
.asciz "IA16-ABI:0.4"
.else
.asciz "IA16-ABI:0.5"
.endif
.p2align 2
.endif
.ifndef NORT
.section .note.ia16.runtime,"",@note
.p2align 2
.long 5, .Lruntime_end-.Lruntime_start, 3
.asciz "IA16"
.p2align 2
.Lruntime_start:
.ifdef WRONGMODEL
.asciz "IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=large"
.else
.asciz "IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=medium"
.endif
.Lruntime_end:
.p2align 2
.endif
