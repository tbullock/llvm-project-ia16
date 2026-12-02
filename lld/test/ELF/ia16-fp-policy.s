# REQUIRES: ia16
# RUN: split-file %s %t
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/auto.s -o %t/auto.o
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/required.s -o %t/required.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/auto.o -o %t/partial.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/partial.o -o %t/again.o
# RUN: not ld.lld -m elf_i386 -r %t/auto.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=required;model=small' %t/auto.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=large' %t/auto.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r %t/auto.o %t/required.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: llvm-ar crs %t/policy.a %t/required.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/auto.o -u leaf %t/policy.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: sed 's/IA16-MODE:real/IA16-MODE:protected/;s/15, 2/20, 2/' %t/auto.s > %t/protected.s
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/protected.s -o %t/protected.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/protected.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: sed 's/ABI:0.5/ABI:0.6/' %t/auto.s > %t/abi.s
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/abi.s -o %t/abi.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: llvm-as %t/input.ll -o %t/input.bc
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/auto.o %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/auto.o %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/missing.s -o %t/missing.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small' %t/auto.o %t/missing.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: cat %t/auto.s %t/required.s > %t/conflict.s
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/conflict.s -o %t/conflict.o
# RUN: not ld.lld -m elf_i386 -r %t/conflict.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=CONFLICT
# RUN: sed 's/fp=auto/fp=automatic/' %t/auto.s > %t/unknown.s
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/unknown.s -o %t/unknown.o
# RUN: not ld.lld -m elf_i386 -r %t/unknown.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: sed 's/IA16-RT:1;provider=dos33;machine=pc/IA16-RT:PMTEST1;provider=pmtest;machine=pcat286/' %t/auto.s > %t/provider.s
# RUN: llvm-mc -triple=ia16 -filetype=obj %t/provider.s -o %t/provider.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/provider.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=PMTEST-MODE
# MISSING: missing IA-16 runtime identity
# CONFLICT: conflicting IA-16 runtime descriptors
# UNKNOWN: unknown IA-16 runtime descriptor
# EXPLICIT: requires explicit matching --ia16-runtime
# MISMATCH: is incompatible with
# MODE: requires explicit real mode
# PMTEST-MODE: PMTEST runtime requires protected mode
# ABI: requires compiler ABI 0.5
# RUN: sed 's/!llvm.module.flags = !{!0, !1, !2}/!llvm.module.flags = !{!0, !1, !2, !3}/' %t/input.ll > %t/flag.ll
# RUN: echo '!3 = !{i32 1, !"ia16-fp-policy", !"auto"}' >> %t/flag.ll
# RUN: llvm-as %t/flag.ll -o %t/flag.bc
# RUN: not ld.lld -m elf_i386 -r %t/flag.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm %t/flag.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: opt -module-summary %t/flag.ll -o %t/thin.bc
# RUN: not ld.lld -m elf_i386 --thinlto-index-only %t/thin.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-ar crs %t/flag.a %t/flag.bc
# RUN: not ld.lld -m elf_i386 -r -u foo %t/flag.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# BITCODE: automatic/required FP runtime requires native object input

#--- auto.s
.section .note.ia16.abi,"",@note
.balign 4
.long 5, 13, 1
.asciz "IA16"
.balign 4
.asciz "IA16-ABI:0.5"
.balign 4
.section .note.ia16.mode,"",@note
.balign 4
.long 5, 15, 2
.asciz "IA16"
.balign 4
.asciz "IA16-MODE:real"
.balign 4
.section .note.ia16.runtime,"",@note
.balign 4
.long 5, 2f-1f, 3
.asciz "IA16"
.balign 4
1: .asciz "IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small"
2: .balign 4
.text
.globl _start
_start: retw
#--- required.s
.section .note.ia16.abi,"",@note
.balign 4
.long 5, 13, 1
.asciz "IA16"
.balign 4
.asciz "IA16-ABI:0.5"
.balign 4
.section .note.ia16.runtime,"",@note
.balign 4
.long 5, 2f-1f, 3
.asciz "IA16"
.balign 4
1: .asciz "IA16-RT:1;provider=dos33;machine=pc;fp=required;model=small"
2: .balign 4
.text
.globl leaf
leaf: retw
#--- input.ll
target triple = "ia16-unknown-unknown"
target datalayout = "e-m:e-p:16:16-p1:32:16-p2:32:16-p3:16:16-i32:16-i64:16-f32:16-f64:16-f80:16-n8:16-S16"
define void @foo() { ret void }
!llvm.module.flags = !{!0, !1, !2}
!0 = !{i32 1, !"ia16-abi-version", i32 1280}
!1 = !{i32 1, !"ia16-memory-model", !"small"}
!2 = !{i32 1, !"ia16-protected-mode", i32 0}
#--- missing.s
.text
.globl missing
missing: retw
