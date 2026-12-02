; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -passes=loop-vectorize -S %s | FileCheck %s
; Native scalar registers do not imply a vector register or vector ISA.
; CHECK-LABEL: define void @add_words
; CHECK-NOT: vector.body
; CHECK-NOT: <{{[0-9]+}} x
; CHECK: add i16
; CHECK: ret void
define void @add_words(ptr noalias %dst, ptr noalias %src) {
entry:
  br label %loop
loop:
  %iv = phi i16 [0, %entry], [%next, %loop]
  %p = getelementptr i16, ptr %src, i16 %iv
  %a = load i16, ptr %p, align 2
  %b = add i16 %a, 7
  %q = getelementptr i16, ptr %dst, i16 %iv
  store i16 %b, ptr %q, align 2
  %next = add nuw i16 %iv, 1
  %done = icmp eq i16 %next, 128
  br i1 %done, label %exit, label %loop
exit:
  ret void
}
