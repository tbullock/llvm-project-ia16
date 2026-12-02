; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -mtriple=ia16-unknown-none-elf -O0 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s --check-prefix=VALID
; RUN: llc -mtriple=ia16-unknown-none-elf -O2 -verify-machineinstrs %t/valid.ll -o - | FileCheck %s --check-prefix=VALID
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/rounded.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=FRAME
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/near-overhead.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=FRAME
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/far-overhead.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=FRAME
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/call-overhead.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=FRAME
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/combined.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=FRAME
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/over-segment.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALLOCA
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/count128.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALLOCA
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/product-overflow.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=ALLOCA
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/byval-in.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=BYVAL
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/byval-out.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=BYVAL
; RUN: not llc -mtriple=ia16-unknown-none-elf -O0 %t/huge-byval.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=VERIFIER
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -O0 %t/call-return.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=CALL
; FRAME: IA-16 static stack extent exceeds 65535 bytes
; ALLOCA: IA-16 narrow allocated object exceeds 32767 bytes
; BYVAL: IA-16 narrow allocated object exceeds 32767 bytes
; VERIFIER: IA-16 narrow allocated object exceeds 32767 bytes
; CALL: IA-16 outgoing call extent exceeds 65535 bytes

; Representability only: available SS:SP and recursive/dynamic capacity require
; the real runtime guard. The near leaf limit includes the return and BP words.
;--- valid.ll
define void @near_limit() noinline optnone {
; VALID-LABEL: near_limit:
; VALID: subw $65530, %sp
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32764 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
define void @far_limit() addrspace(5) noinline optnone {
; VALID-LABEL: far_limit:
; VALID: subw $65528, %sp
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32762 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
declare void @callee(i16)
define void @frameless_call() {
; VALID-LABEL: frameless_call:
; VALID-NOT: subw
; VALID: pushw
; VALID: callw callee
; VALID-NEXT: addw $2, %sp
; VALID: retw
  call void @callee(i16 7)
  ret void
}
;--- rounded.ll
define void @rounded() noinline optnone {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p.split = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.split
  %p = alloca [3 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- near-overhead.ll
define void @near_overhead() noinline optnone {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- far-overhead.ll
define void @far_overhead() addrspace(5) noinline optnone {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32764 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- call-overhead.ll
declare void @callee()
define void @call_overhead() noinline optnone {
  %p.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %p.extra
  %p = alloca [32764 x i8], align 2
  store volatile i8 1, ptr %p
  call void @callee()
  ret void
}
;--- combined.ll
define void @combined() noinline optnone {
  %a.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %a.extra
  %a = alloca [7234 x i8], align 2
  %b.extra = alloca [32766 x i8], align 2
  store volatile i8 1, ptr %b.extra
  %b = alloca [7234 x i8], align 2
  store volatile i8 1, ptr %a
  store volatile i8 2, ptr %b
  ret void
}
;--- over-segment.ll
define void @over_segment() noinline optnone {
  %p = alloca [65536 x i8], align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- count128.ll
define void @count128() noinline optnone {
  %p = alloca i8, i128 18446744073709551617, align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- product-overflow.ll
define void @product_overflow() noinline optnone {
  %p = alloca [2 x i8], i64 9223372036854775808, align 2
  store volatile i8 1, ptr %p
  ret void
}
;--- byval-in.ll
define void @byval_in(ptr byval([65536 x i8]) %p) {
  ret void
}
;--- byval-out.ll
declare void @take(ptr byval([65536 x i8]))
define void @byval_out(ptr %p) {
  call void @take(ptr byval([65536 x i8]) %p)
  ret void
}
;--- huge-byval.ll
; Original allocated-object admission rejects even this huge count before codegen.
define void @huge_byval(ptr byval([4294967298 x i8]) %p) {
  ret void
}
;--- call-return.ll
declare void @take(ptr byval([32766 x i8]), ptr byval([32766 x i8]), i16)
define void @call_return(ptr %p) {
  call void @take(ptr byval([32766 x i8]) %p, ptr byval([32766 x i8]) %p, i16 0)
  ret void
}
