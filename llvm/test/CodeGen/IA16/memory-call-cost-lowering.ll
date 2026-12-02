; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i80286 %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16 -mcpu=i8086 -code-model=tiny %s -o - | FileCheck %s --check-prefix=TINY

; Near/SS align1 decomposes, far align1 keeps custom word accesses.
; CHECK-LABEL: near32:
; CHECK-DAG: movb (%{{bx|si|di}}),
; CHECK-DAG: movb 1(%{{bx|si|di}}),
; CHECK-DAG: movb 2(%{{bx|si|di}}),
; CHECK-DAG: movb 3(%{{bx|si|di}}),
; CHECK-DAG: shlw
; CHECK-DAG: shlw
; CHECK-DAG: orw
; CHECK-DAG: orw
; CHECK: retw
; CHECK-LABEL: far32:
; CHECK: addw
; CHECK-NEXT: adcw
; CHECK: pushw %es
; CHECK-NEXT: movw {{.*}}, %es
; CHECK-NEXT: movw %es:
; CHECK-NEXT: popw %es
; CHECK: pushw %es
; CHECK-NEXT: movw {{.*}}, %es
; CHECK-NEXT: movw %es:
; CHECK-NEXT: popw %es
; CHECK-LABEL: farstore:
; CHECK: movw {{.*}}, %es:
; CHECK-LABEL: ss16:
; CHECK: movw %ss:
; CHECK-LABEL: dc:
; CHECK: pushw %ax
; CHECK-NEXT: callw c
; CHECK-NEXT: addw $2, %sp
; CHECK-LABEL: df:
; CHECK: .byte 154
; CHECK: addw $2, %sp
; TINY-LABEL: df:
; TINY: pushw %cs
; TINY-NEXT: callw f
; CHECK-LABEL: if:
; CHECK: movw %cx, -2(%bp)
; CHECK: movw %cx, -4(%bp)
; CHECK: lcallw *%ss:-4(%bp)
; CHECK: addw $2, %sp
; CHECK-LABEL: std:
; CHECK: callw s
; CHECK-NOT: addw $2, %sp
; CHECK: retw

define i32 @near32(ptr %p) { %v = load i32, ptr %p, align 1
ret i32 %v }
define i32 @far32(ptr addrspace(1) %p) { %v = load i32, ptr addrspace(1) %p, align 1
ret i32 %v }
define void @farstore(ptr addrspace(1) %p, i32 %x) { store i32 %x, ptr addrspace(1) %p, align 1
ret void }
define i16 @ss16(ptr addrspace(3) %p) { %v = load i16, ptr addrspace(3) %p, align 2
ret i16 %v }
declare i16 @c(i16) addrspace(4)
declare i16 @f(i16) addrspace(5)
declare x86_stdcallcc i16 @s(i16) addrspace(4)
declare x86_regcallcc i16 @r(i16,i32,i16) addrspace(4)
define i16 @dc(i16 %x) { %r = call addrspace(4) i16 @c(i16 %x)
%a = add i16 %r, 1
ret i16 %a }
define i16 @df(i16 %x) { %r = call addrspace(5) i16 @f(i16 %x)
%a = add i16 %r, 1
ret i16 %a }
define i16 @if(ptr addrspace(5) %f, i16 %x) { %r = call addrspace(5) i16 %f(i16 %x)
ret i16 %r }
define i16 @std(i16 %x) { %r = call x86_stdcallcc addrspace(4) i16 @s(i16 %x)
ret i16 %r }

; Explicitly align the word fragments; the second near word uses a short
; displacement from the same base.
; CHECK-LABEL: aligned_near:
; CHECK-DAG: movw (%[[BASE:bx|si|di]]),
; CHECK-DAG: movw 2(%[[BASE]]),
; CHECK: retw
define i32 @aligned_near(ptr %p) {
 %v = load i32, ptr %p, align 2
 ret i32 %v
}
; CHECK-LABEL: odd_ss:
; CHECK: movb %ss:
; CHECK: shlw
; CHECK: movb %ss:
; CHECK: orw
define i16 @odd_ss(ptr addrspace(3) %p) {
 %v = load i16, ptr addrspace(3) %p, align 1
 ret i16 %v
}
; CHECK-LABEL: odd_payload:
; CHECK: movb 2(%{{bx|si|di}}), %al
; CHECK-NEXT: movb $0, %ah
; CHECK: movw (%{{bx|si|di}}), [[LOW:%[a-z]+]]
; CHECK-NEXT: pushw %ax
; CHECK-NEXT: pushw [[LOW]]
; CHECK: callw payload
; CHECK: addw $4, %sp
declare void @payload(ptr byval([3 x i8])) addrspace(4)
define void @odd_payload(ptr %p) {
 call addrspace(4) void @payload(ptr byval([3 x i8]) %p)
 ret void
}
; Hidden result address and reloaded words belong to the caller estimate.
; CHECK-LABEL: wide_result:
; CHECK: leaw
; CHECK: pushw
; CHECK: callw wide
; CHECK: addw $2, %sp
; CHECK: movw -
declare i64 @wide() addrspace(4)
define i64 @wide_result() {
 %r = call addrspace(4) i64 @wide()
 ret i64 %r
}
