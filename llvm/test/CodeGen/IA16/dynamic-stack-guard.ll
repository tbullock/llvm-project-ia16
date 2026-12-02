; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -mtriple=ia16-unknown-none-elf -code-model=tiny -O0 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s --check-prefix=NEAR
; RUN: llc -mtriple=ia16-unknown-none-elf -code-model=small -O0 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s --check-prefix=NEAR
; RUN: llc -mtriple=ia16-unknown-none-elf -code-model=medium -O0 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s --check-prefix=FAR
; RUN: llc -mtriple=ia16-unknown-none-elf -code-model=large -O0 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s --check-prefix=FAR
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -stop-before=prolog-epilog %t/valid.ll -o - | FileCheck %s --check-prefix=ALIGN-MIR
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/wide.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=WIDE
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/alignment.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALIGN
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/scalable.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=SCALABLE
; WIDE: IA-16 dynamic allocation count exceeds 64-bit guard ABI
; ALIGN: IA-16 stack allocation alignment exceeds guard ABI
; SCALABLE: IA-16 does not support scalable narrow allocations
; Compact uses small code model; huge uses large. Guard function code width is
; selected by the runtime's model even inside an explicit near function.
; The fourth word carries outgoing-call headroom. The runtime implements
; the full count/extent, alignment and live stack-floor/reserve check.
;--- valid.ll
declare void @sink(ptr)
define void @raw_count(i64 %n) addrspace(4) noinline {
; NEAR-LABEL: raw_count:
; NEAR: callw __ia16_check_stack_extent
; NEAR: addw $20, %sp
; NEAR: subw
; FAR-LABEL: raw_count:
; FAR: R_386_16, __ia16_check_stack_extent
; FAR: addw $20, %sp
; FAR: subw
  %p = alloca i16, i64 %n, align 16
  call void @sink(ptr %p)
  ret void
}
define void @constant_nonentry(i16 %choice) addrspace(4) noinline {
entry:
  %test = icmp eq i16 %choice, 0
  br i1 %test, label %allocate, label %done
allocate:
; NEAR-LABEL: constant_nonentry:
; NEAR: callw __ia16_check_stack_extent
; NEAR: addw $20, %sp
; FAR-LABEL: constant_nonentry:
; FAR: R_386_16, __ia16_check_stack_extent
; FAR: addw $20, %sp
  %p = alloca i8, i32 32767, align 2
  call void @sink(ptr %p)
  br label %done
done:
  ret void
}
define void @largest_alignment(i32 %n) addrspace(4) noinline {
; ALIGN-MIR-LABEL: name: largest_alignment
; ALIGN-MIR: maxAlignment: 2
; ALIGN-MIR: name: p, type: variable-sized, offset: 0, alignment: 1,
; ALIGN-MIR: renamable $[[ALIGNREG:[a-z]+]] = MOV16ri -32768
; ALIGN-MIR-NEXT: MOV16mr %stack.[[ALIGNSLOT:[0-9]+]], 1, $noreg, 0, $noreg, $[[ALIGNREG]]
; ALIGN-MIR: IA16_CALLpcrel16 &__ia16_check_stack_extent
; ALIGN-MIR: $[[RELOADREG:[a-z]+]] = MOV16rm %stack.[[ALIGNSLOT]], 1, $noreg, 0, $noreg
; ALIGN-MIR: renamable $[[RESULTREG:[a-z]+]] = SUB16rr
; ALIGN-MIR-NEXT: renamable $[[RESULTREG]] = AND16rr killed renamable $[[RESULTREG]], killed renamable $[[RELOADREG]]
; ALIGN-MIR-NEXT: $sp = COPY renamable $[[RESULTREG]]
; NEAR-LABEL: largest_alignment:
; NEAR: callw __ia16_check_stack_extent
; FAR-LABEL: largest_alignment:
; FAR: R_386_16, __ia16_check_stack_extent
  %p = alloca i8, i32 %n, align 32768
  call void @sink(ptr %p)
  ret void
}
;--- wide.ll
declare void @sink(ptr)
define void @wide(i128 %n) {
  %p = alloca i8, i128 %n, align 2
  call void @sink(ptr %p)
  ret void
}
;--- alignment.ll
declare void @sink(ptr)
define void @aligned(i32 %n) {
  %p = alloca i8, i32 %n, align 65536
  call void @sink(ptr %p)
  ret void
}
;--- scalable.ll
declare void @sink(ptr)
define void @scalable(i32 %n) {
  %p = alloca <vscale x 2 x i16>, i32 %n, align 2
  call void @sink(ptr %p)
  ret void
}
