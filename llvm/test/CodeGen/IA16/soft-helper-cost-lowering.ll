; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i80186 %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i8086 -code-model=medium %s -o - | FileCheck %s --check-prefix=FAR

; CHECK-LABEL: add32:
; CHECK: movw 4(%bp),
; CHECK-COUNT-4: pushw
; CHECK: callw __addsf3
; CHECK-NEXT: addw $8, %sp
; CHECK-LABEL: add64:
; CHECK: leaw
; CHECK: callw __adddf3
; CHECK-NEXT: addw $18, %sp
; CHECK: movw -
; CHECK-LABEL: neg32:
; CHECK: movw $-32768,
; CHECK: xorw
; CHECK-NOT: call
; CHECK: retw
; CHECK-LABEL: to32:
; CHECK: callw __fixdfsi
; CHECK-NEXT: addw $8, %sp
; FAR-LABEL: add32:
; FAR: .byte 154
; FAR: R_386_16, __addsf3
; FAR: addw $8, %sp
; FAR-LABEL: add64:
; FAR: .byte 154
; FAR: R_386_16, __adddf3
; FAR: addw $18, %sp

define float @add32(float %a, float %b) {
 %r = fadd float %a, %b
 ret float %r
}
define double @add64(double %a, double %b) {
 %r = fadd double %a, %b
 ret double %r
}
define float @neg32(float %a) {
 %r = fneg float %a
 ret float %r
}
define i32 @to32(double %a) {
 %r = fptosi double %a to i32
 ret i32 %r
}

; CHECK-LABEL: sitofp_8_float:
; CHECK: xorw
; CHECK: sarw
; CHECK: callw __floatsisf
; CHECK: addw $4, %sp
define float @sitofp_8_float(i8 %a) { %r = sitofp i8 %a to float
ret float %r }

; CHECK-LABEL: uitofp_16_double:
; CHECK: leaw
; CHECK: callw __floatunsidf
; CHECK: addw $6, %sp
define double @uitofp_16_double(i16 %a) { %r = uitofp i16 %a to double
ret double %r }

; CHECK-LABEL: fptoui_float_64:
; CHECK: leaw
; CHECK: callw __fixunssfdi
; CHECK: addw $6, %sp
define i64 @fptoui_float_64(float %a) { %r = fptoui float %a to i64
ret i64 %r }

; CHECK-LABEL: extend:
; CHECK: leaw
; CHECK: callw __extendsfdf2
; CHECK: addw $6, %sp
define double @extend(float %a) { %r = fpext float %a to double
ret double %r }

; CHECK-LABEL: truncate:
; CHECK: callw __truncdfsf2
; CHECK: addw $8, %sp
define float @truncate(double %a) { %r = fptrunc double %a to float
ret float %r }
