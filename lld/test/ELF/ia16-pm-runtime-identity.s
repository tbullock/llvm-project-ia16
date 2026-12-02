# IA-16 protected hosted runtime identities are admitted only in protected mode.
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/pm.s -o %t/pm.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/pm-real.s -o %t/pm-real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/dos-real.s -o %t/dos-real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/dos-protected.s -o %t/dos-protected.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/no-mode.s -o %t/no-mode.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/no-runtime.s -o %t/no-runtime.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/unknown.s -o %t/unknown.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/provider.s -o %t/provider.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/machine.s -o %t/machine.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/fp.s -o %t/fp.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/model.s -o %t/model.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=large' %t/pm.o -o %t/valid.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=large' %t/dos-real.o -o %t/dos-valid.o
# RUN: not ld.lld -m elf_i386 -r %t/pm-real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=PMMODE
# RUN: not ld.lld -m elf_i386 -r %t/no-mode.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=PMMODE
# RUN: not ld.lld -m elf_i386 -r %t/dos-protected.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=DOSMODE
# RUN: not ld.lld -m elf_i386 -r %t/pm.o %t/dos-real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=large' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r %t/unknown.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r %t/provider.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r %t/machine.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r %t/fp.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r %t/model.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=small' %t/pm.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPECTED
# PMMODE: IA-16 DPMI runtime requires protected mode
# DOSMODE: IA-16 DOS runtime requires real mode
# MISMATCH: is incompatible with
# MISSING: missing IA-16 runtime identity
# UNKNOWN: unknown IA-16 runtime descriptor
# EXPECTED: invalid expected IA-16 runtime identity

#--- common.inc
.code16
.text
retw
.section .note.ia16.abi,"",@note
.balign 4
.long 5,13,1
.asciz "IA16"
.balign 4
.asciz "IA16-ABI:0.5"
.balign 4
.macro MODE protected
.pushsection .note.ia16.mode,"",@note
.balign 4
.long 5,2f-1f,2
.asciz "IA16"
.balign 4
1:
.if \protected
.asciz "IA16-MODE:protected"
.else
.asciz "IA16-MODE:real"
.endif
2:
.balign 4
.popsection
.endm
.macro RT identity:vararg
.pushsection .note.ia16.runtime,"",@note
.balign 4
.long 5,2f-1f,3
.asciz "IA16"
.balign 4
1:
.asciz \identity
2:
.balign 4
.popsection
.endm
#--- pm.s
.include "common.inc"
MODE 1
RT "IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=large"
#--- pm-real.s
.include "common.inc"
MODE 0
RT "IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=large"
#--- dos-real.s
.include "common.inc"
MODE 0
RT "IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=large"
#--- dos-protected.s
.include "common.inc"
MODE 1
RT "IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=large"
#--- no-mode.s
.include "common.inc"
RT "IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=large"
#--- no-runtime.s
.include "common.inc"
MODE 1
#--- unknown.s
.include "common.inc"
MODE 1
RT "IA16-RT:PM9;provider=dpmi09;machine=pc386host;fp=soft;model=large"
#--- provider.s
.include "common.inc"
MODE 1
RT "IA16-RT:PM1;provider=unix;machine=pc386host;fp=soft;model=large"
#--- machine.s
.include "common.inc"
MODE 1
RT "IA16-RT:PM1;provider=dpmi09;machine=pc;fp=soft;model=large"
#--- fp.s
.include "common.inc"
MODE 1
RT "IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=x87;model=large"
#--- model.s
.include "common.inc"
MODE 1
RT "IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=small"
