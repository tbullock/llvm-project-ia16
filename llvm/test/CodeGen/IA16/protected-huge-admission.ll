; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: not opt -disable-verify -passes=globaldce -disable-output %t/vaarg-scalable.ll 2>&1 | FileCheck %s --check-prefix=SCALABLE
; RUN: not opt -disable-verify -passes=globaldce -disable-output %t/vaarg-size.ll 2>&1 | FileCheck %s --check-prefix=OBJECT-SIZE
; RUN: not opt -passes=globaldce -disable-output %t/call-byval-size.ll 2>&1 | FileCheck %s --check-prefix=OBJECT-SIZE
; RUN: not opt -passes=globaldce -disable-output %t/byval-size.ll 2>&1 | FileCheck %s --check-prefix=OBJECT-SIZE
; RUN: not opt -passes=globaldce -disable-output %t/stack-count.ll 2>&1 | FileCheck %s --check-prefix=OBJECT-SIZE
; RUN: not opt -passes=globaldce -disable-output %t/stack-size.ll 2>&1 | FileCheck %s --check-prefix=OBJECT-SIZE
; RUN: not opt -passes=globaldce -disable-output %t/far-size.ll 2>&1 | FileCheck %s --check-prefix=OBJECT-SIZE
; RUN: not opt -passes=globaldce -disable-output %t/near-size.ll 2>&1 | FileCheck %s --check-prefix=OBJECT-SIZE
; RUN: not opt -disable-verify -disable-output %t/shape.ll 2>&1 | FileCheck %s --check-prefix=SHAPE
; OBJECT-SIZE: narrow allocated object exceeds 32767 bytes
; SCALABLE: does not support scalable narrow allocations
; SHAPE: IA-16 module flag keys require strings
; RUN: not opt -passes=globaldce -disable-output %t/alias.ll 2>&1 | FileCheck %s --check-prefix=ATTACHED
; RUN: not opt -passes=globaldce -disable-output %t/prefix.ll 2>&1 | FileCheck %s --check-prefix=ATTACHED
; ATTACHED: IA-16 protected huge code/data conversion is unsupported
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/low-domain.ll 2>&1 | FileCheck %s --check-prefix=LOW-DOMAIN
; LOW-DOMAIN: logical pointer exceeds its 28-bit domain
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/codecast.ll 2>&1 | FileCheck %s --check-prefix=CODECAST
; CODECAST: code/data conversion is unsupported
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/malformed.ll 2>&1 | FileCheck %s --check-prefix=MALFORMED
; MALFORMED: ABI and memory-model flags require string values
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/merge.ll 2>&1 | FileCheck %s --check-prefix=MERGE
; MERGE: identity flags require Error merge behavior
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/version.ll 2>&1 | FileCheck %s --check-prefix=VERSION
; VERSION: requires target-abi huge-pm and ABI version 0.6
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/mode.ll 2>&1 | FileCheck %s --check-prefix=MODE
; MODE: requires explicit protected mode
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/layout.ll 2>&1 | FileCheck %s --check-prefix=LAYOUT
; LAYOUT: explicit compatible input triple and data layout
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/global-align.ll 2>&1 | FileCheck %s --check-prefix=GLOBAL-ALIGN
; GLOBAL-ALIGN: data placement alignment exceeds 16 bytes
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/stack-align.ll 2>&1 | FileCheck %s --check-prefix=STACK-ALIGN
; STACK-ALIGN: stack placement alignment exceeds 16 bytes
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/domain.ll 2>&1 | FileCheck %s --check-prefix=DOMAIN
; DOMAIN: logical pointer exceeds its 28-bit domain
; RUN: not opt -disable-verify -passes=instcombine -disable-output %t/selector.ll 2>&1 | FileCheck %s --check-prefix=SELECTOR
; SELECTOR: AS1 requires a canonical nonzero selector divisible by 16
; RUN: not opt -mtriple=i386-unknown-none-elf -disable-output %t/good.ll 2>&1 | FileCheck %s --check-prefix=OVERRIDE
; OVERRIDE: explicit compatible input triple and data layout
; RUN: not llc -mcpu=i80286 -target-abi=huge -o /dev/null %t/good.ll 2>&1 | FileCheck %s --check-prefix=CONFLICT
; CONFLICT: target-abi option differs from module flag
; RUN: opt -disable-verify -passes=instcombine -disable-output %t/good.ll

;--- version.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

;--- mode.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 0}

;--- layout.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

;--- global-align.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
@g = addrspace(2) global i8 0, align 32

;--- stack-align.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { %p = alloca i8, align 32, addrspace(3)
 ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

;--- domain.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
@g = addrspace(2) global ptr addrspace(2) inttoptr (i32 268435456 to ptr addrspace(2))

;--- selector.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
@g = addrspace(2) global ptr addrspace(1) inttoptr (i32 4718592 to ptr addrspace(1))

;--- good.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

;--- merge.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 4, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

;--- malformed.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", i32 6}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

;--- codecast.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
@p = addrspace(2) global ptr addrspace(1) addrspacecast (ptr addrspace(5) @f to ptr addrspace(1))

;--- low-domain.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
@p = addrspace(2) global ptr addrspace(2) inttoptr (i32 1 to ptr addrspace(2))
;--- alias.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
@bad = alias i8, addrspacecast (ptr addrspace(5) @code to ptr addrspace(2))
define void @code() addrspace(5) { ret void }
;--- prefix.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
define void @code() addrspace(5) prefix ptr addrspace(2) addrspacecast (ptr addrspace(5) @code to ptr addrspace(2)) { ret void }
;--- shape.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3, !4}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}


!4 = !{i32 1, i32 7, i32 9}

;--- near-size.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

@oversized = global [32768 x i8] zeroinitializer

;--- far-size.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

@oversized = addrspace(1) global [32768 x i8] zeroinitializer

;--- stack-size.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

define void @oversized() addrspace(5) { %p = alloca [16384 x i16], align 2, addrspace(3)
 ret void }

;--- stack-count.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

define void @oversized() addrspace(5) { %p = alloca i16, i64 18446744073709551615, align 2, addrspace(3)
 ret void }

;--- byval-size.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

declare void @oversized(ptr byval([32768 x i8])) addrspace(5)

;--- call-byval-size.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

define void @oversized(ptr addrspace(5) %callee, ptr %p) addrspace(5) {
 call addrspace(5) void %callee(ptr byval([32768 x i8]) %p)
 ret void
}

;--- vaarg-size.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

define internal void @unused(ptr %ap) addrspace(5) {
 %v = va_arg ptr %ap, <32768 x i8>
 ret void
}

;--- vaarg-scalable.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
define i16 @f() addrspace(5) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-memory-model", !"huge"}
!2 = !{i32 1, !"ia16-abi-version", i32 1536}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}

define internal void @unused(ptr %ap) addrspace(5) {
 %v = va_arg ptr %ap, <vscale x 2 x i8>
 ret void
}
