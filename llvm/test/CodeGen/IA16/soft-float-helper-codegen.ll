; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s

; Legalized multiword operations can leave an undefined high half.  IA-16
; must select that value without requiring a concrete instruction.
define i32 @return_undef_halves() {
; CHECK-LABEL: return_undef_halves:
; CHECK: retw
entry:
  ret i32 undef
}

declare i32 @callee(i32, i16)

; Expanding a select used by an outgoing argument splits the block after the
; call sequence starts.  The introduced blocks must inherit its frame depth.
define i32 @select_in_call_argument(i1 %take, i16 %left, i16 %right,
                                    i32 %wide) {
; CHECK-LABEL: select_in_call_argument:
; CHECK: callw callee
; CHECK: retw
entry:
  %arg = select i1 %take, i16 %left, i16 %right
  %result = call i32 @callee(i32 %wide, i16 %arg)
  ret i32 %result
}

; Unoptimized compiler-rt sources compare byte-sized fields and materialize
; the predicate as a word.  Preserve signed byte semantics while selecting the
; target's word-valued SETCC pseudo.
define i16 @byte_signed_setcc_word_result(i8 %left, i8 %right) {
; CHECK-LABEL: byte_signed_setcc_word_result:
; CHECK: movw $128
; CHECK: xorw
; CHECK: subw
; CHECK: cmpw
; CHECK: jl
; CHECK: retw
entry:
  %condition = icmp slt i8 %left, %right
  %result = zext i1 %condition to i16
  ret i16 %result
}

define i16 @byte_unsigned_setcc_word_result(i8 %left, i8 %right) {
; CHECK-LABEL: byte_unsigned_setcc_word_result:
; CHECK-NOT: movw $128
; CHECK: xorw
; CHECK-NOT: movw $128
; CHECK: xorw
; CHECK-NOT: movw $128
; CHECK: cmpw
; CHECK-NOT: movw $128
; CHECK: jb
; CHECK: retw
entry:
  %condition = icmp ult i8 %left, %right
  %result = zext i1 %condition to i16
  ret i16 %result
}

define i16 @byte_equal_setcc_word_result(i8 %left, i8 %right) {
; CHECK-LABEL: byte_equal_setcc_word_result:
; CHECK-NOT: movw $128
; CHECK: xorw
; CHECK-NOT: movw $128
; CHECK: xorw
; CHECK-NOT: movw $128
; CHECK: cmpw
; CHECK-NOT: movw $128
; CHECK: je
; CHECK: retw
entry:
  %condition = icmp eq i8 %left, %right
  %result = zext i1 %condition to i16
  ret i16 %result
}
