# REQUIRES: x86
# RUN: rm -rf %t && split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/input.s -o %t/input.o
# RUN: ld.lld -T %t/good.ld %t/input.o -o %t/good
# RUN: llvm-readelf -x .caller -x .data %t/good | FileCheck %s --check-prefix=GOOD
# RUN: ld.lld -r %t/input.o -o %t/partial.o
# RUN: llvm-readelf -r %t/partial.o | FileCheck %s --check-prefix=PARTIAL
# RUN: ld.lld -T %t/good.ld %t/partial.o -o %t/partial
# RUN: llvm-readelf -x .caller -x .data %t/partial | FileCheck %s --check-prefix=GOOD
# RUN: not ld.lld -T %t/target-cross.ld %t/input.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=TARGET
# RUN: not ld.lld -T %t/caller-cross.ld %t/input.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=CALLER
# RUN: not ld.lld -T %t/bad-base.ld %t/input.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=TARGET
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/unmarked.s -o %t/unmarked.o
# RUN: not ld.lld -r %t/unmarked.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/marker.s -o %t/marker.o
# RUN: ld.lld -T %t/good.ld %t/marker.o -o %t/marker
# RUN: llvm-readelf -x .caller %t/marker | FileCheck %s --check-prefix=MARKER
# RUN: ld.lld -r %t/marker.o -o %t/marker-r.o
# RUN: not ld.lld -T %t/caller-cross.ld %t/marker-r.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=CALLER
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/data-target.s -o %t/data-target.o
# RUN: not ld.lld -T %t/mixed.ld %t/data-target.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUT
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/addend.s -o %t/addend.o
# RUN: not ld.lld -T %t/good.ld %t/addend.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUT
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/bad-marker.s -o %t/bad-marker.o
# RUN: not ld.lld -r %t/bad-marker.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=SYMBOL
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/end-marker.s -o %t/end-marker.o
# RUN: not ld.lld -r %t/end-marker.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXTENT
# RUN: not ld.lld -r -T %t/mixed.ld %t/data-target.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUT
# RUN: not ld.lld -r -T %t/good.ld %t/addend.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUT
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/numeric.s -o %t/numeric.o
# RUN: ld.lld -T %t/numeric.ld %t/numeric.o -o %t/numeric
# RUN: ld.lld -e 0 -T %t/good.ld %t/input.o -o %t/fallback
# RUN: not ld.lld -T %t/noexec.ld %t/marker.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=CALLER
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/x-marker.s -o %t/x-marker.o
# RUN: not ld.lld -r -T %t/x-merged.ld %t/x-marker.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXTENT
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/x-target.s -o %t/x-target.o
# RUN: not ld.lld -r -T %t/x-merged.ld %t/x-target.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUT
# RUN: llvm-mc -triple=i386 -filetype=obj -I %t %t/undefined.s -o %t/undefined.o
# RUN: ld.lld -r %t/undefined.o -o %t/undefined-r.o
# GOOD: Hex dump of section '.caller':
# GOOD-NEXT: 0x00380100 0002cb
# GOOD: Hex dump of section '.data':
# GOOD-NEXT: 0x00400100 0002
# PARTIAL-COUNT-2: R_386_PCODE16
# INPUT: protected IA-16 near-code target is outside its allocated executable input section
# TARGET: protected IA-16 near-code target is outside its primary code bank
# CALLER: protected IA-16 near-code reference is outside its primary code bank
# MODE: relocation R_386_PCODE16 requires explicitly protected IA-16 output
# MARKER: Hex dump of section '.caller':
# MARKER-NEXT: 0x00380100 ffd0cb
# SYMBOL: protected near-call marker requires symbol index zero
# EXTENT: protected near-call marker requires an executable input instruction

## A legacy single-bank script needs no __ia16_code_base symbol. Separate
## executable output sections in the same selector are still one code bank.
#--- good.ld
ENTRY(_start)
SECTIONS {
 .caller 0x380100 : { *(.text.caller) }
 .target 0x380200 : { *(.text.target .text.target.next) }
 .data 0x400100 : { *(.data) }
}
#--- target-cross.ld
ENTRY(_start)
SECTIONS {
 .caller 0x380100 : { *(.text.caller) }
 .data 0x400100 : { *(.data) }
 .target 0x600200 : { *(.text.target) }
}
#--- caller-cross.ld
ENTRY(_start)
__ia16_code_base = 0x380000;
SECTIONS {
 .target 0x380200 : { *(.text.target .text.target.next) }
 .data 0x400100 : { *(.data) }
 .caller 0x600100 : { *(.text.caller) }
}
#--- bad-base.ld
ENTRY(_start)
__ia16_code_base = 0x380010;
SECTIONS {
 .caller 0x380100 : { *(.text.caller) }
 .target 0x380200 : { *(.text.target .text.target.next) }
 .data 0x400100 : { *(.data) }
}
#--- input.s
.section .text.caller,"ax",@progbits
.globl _start
_start:
 .reloc ., R_386_PCODE16, target
 .short 0
 lret
.section .text.target,"ax",@progbits
.globl target
.type target,@function
target:
 ret
.size target,.-target
.data
 .reloc ., R_386_PCODE16, target
 .short 0
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
#--- marker.s
.code16
.section .text.caller,"ax",@progbits
.globl _start
_start:
 .reloc ., R_386_PCALL16, 0
 callw *%ax
 lret
.include "mode.inc"
#--- data-target.s
.section .text.caller,"ax",@progbits
.globl _start
_start:
 .reloc ., R_386_PCODE16, target
 .short 0
 lret
.section .text.seed,"ax",@progbits
 ret
.section .data.target,"aw",@progbits
target:
 .byte 0
.include "mode.inc"
#--- mixed.ld
ENTRY(_start)
SECTIONS {
 .caller 0x380100 : { *(.text.caller) }
 .target 0x380200 : { *(.text.seed) *(.data.target) }
}
#--- addend.s
.section .text.caller,"ax",@progbits
.globl _start
_start:
 .reloc ., R_386_PCODE16, target
 .short 1
 lret
.section .text.target,"ax",@progbits
target:
 ret
.section .text.target.next,"ax",@progbits
 ret
.include "mode.inc"
#--- mode.inc
.section .note.ia16.mode,"",@note
.p2align 2
.long 5,20,2
.asciz "IA16"
.p2align 2
.asciz "IA16-MODE:protected"
.p2align 2
#--- bad-marker.s
.code16
.section .text.caller,"ax",@progbits
_start:
 .reloc ., R_386_PCALL16, _start
 callw *%ax
.include "mode.inc"
#--- end-marker.s
.code16
.section .text.caller,"ax",@progbits
 callw *%ax
 .reloc ., R_386_PCALL16, 0
.include "mode.inc"
#--- unmarked.s
.data
 .reloc ., R_386_PCODE16, target
 .short 0
.section .text.target,"ax",@progbits
.globl target
target:
 ret

#--- numeric.s
.code16
.section .text.lowest,"ax",@progbits
 ret
.section .text.caller,"ax",@progbits
 .reloc ., R_386_PCALL16, 0
 callw *%ax
 lret
.include "mode.inc"
#--- numeric.ld
ENTRY(0x600100)
SECTIONS {
 .lowest 0x380100 : { *(.text.lowest) }
 .caller 0x600100 : { *(.text.caller) }
}
#--- noexec.ld
ENTRY(_start)
PHDRS { code PT_LOAD FLAGS(4); }
SECTIONS {
 .caller 0x380100 : { *(.text.caller) } :code
}
#--- x-marker.s
.code16
.section .text.seed,"ax",@progbits
 ret
.section .x.marker,"x",@progbits
 .reloc ., R_386_PCALL16, 0
 callw *%ax
.include "mode.inc"
#--- x-target.s
.section .text.seed,"ax",@progbits
 ret
.section .x.target,"x",@progbits
 target:
 ret
.data
 .reloc ., R_386_PCODE16, target
 .short 0
.include "mode.inc"
#--- x-merged.ld
SECTIONS {
 .text : { *(.text.seed) *(.x.marker) *(.x.target) }
 .data : { *(.data) }
}
#--- undefined.s
.data
 .reloc ., R_386_PCODE16, target
 .short 0
.include "mode.inc"
