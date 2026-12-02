; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -mcpu=i8086 -passes=speculative-execution -S %s | FileCheck %s --check-prefix=IR
; RUN: opt -mtriple=ia16 -mcpu=i8086 -passes=speculative-execution -S %s | llc -mtriple=ia16 -mcpu=i8086 | FileCheck %s --check-prefix=ASM

; A safe far call used to be hoisted at cost one. The caller's far-transfer
; work now exceeds the normal speculation budget; cheap near calls still hoist.
; IR-LABEL: define i16 @conditional_far
; IR: entry:
; IR-NEXT: br i1
; IR: taken:
; IR-NEXT: %v = call addrspace(5) i16 @pure_far()
; ASM-LABEL: conditional_far:
; ASM: je
; ASM: .byte 154
; ASM: retw
; IR-LABEL: define i16 @conditional_near
; IR: entry:
; IR-NEXT: %v = call addrspace(4) i16 @pure_near()
; IR-NEXT: br i1
; ASM-LABEL: conditional_near:
; ASM: callw pure_near
; ASM: je

declare i16 @pure_far() addrspace(5) nounwind speculatable willreturn memory(none)
declare i16 @pure_near() addrspace(4) nounwind speculatable willreturn memory(none)
define i16 @conditional_far(i1 %c) {
entry: br i1 %c, label %taken, label %exit
taken: %v = call addrspace(5) i16 @pure_far()
br label %exit
exit: %r = phi i16 [0, %entry], [%v, %taken]
ret i16 %r
}
define i16 @conditional_near(i1 %c) {
entry: br i1 %c, label %taken, label %exit
taken: %v = call addrspace(4) i16 @pure_near()
br label %exit
exit: %r = phi i16 [0, %entry], [%v, %taken]
ret i16 %r
}

; The same profitability path must see the caller work of implicit soft helpers.
; IR-LABEL: define float @conditional_soft_add
; IR: entry:
; IR-NEXT: br i1
; IR: taken:
; IR-NEXT: %sum = fadd float %a, %b
; ASM-LABEL: conditional_soft_add:
; The false path must bypass the helper, not just precede it textually.
; ASM: jne [[SOFT_TAKEN:.LBB[0-9]+_[0-9]+]]
; ASM-NEXT: jmp [[SOFT_EXIT:.LBB[0-9]+_[0-9]+]]
; ASM: [[SOFT_TAKEN]]:
; ASM: callw __addsf3
; ASM: [[SOFT_EXIT]]:
; ASM: retw
define float @conditional_soft_add(i1 %condition, float %a, float %b) {
entry:
 br i1 %condition, label %taken, label %exit
taken:
 %sum = fadd float %a, %b
 br label %exit
exit:
 %result = phi float [0.0, %entry], [%sum, %taken]
 ret float %result
}
