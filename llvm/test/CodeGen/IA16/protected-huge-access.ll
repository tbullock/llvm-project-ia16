; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -o /dev/null %t/load.ll 2>&1 | FileCheck %s
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -o /dev/null %t/store.ll 2>&1 | FileCheck %s
; CHECK: IA-16 huge memory access is unsupported in protected mode

;--- load.ll
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

define i16 @invalid_load(ptr addrspace(2) %p) {
  %value = load i16, ptr addrspace(2) %p, align 2
  ret i16 %value
}

!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}

;--- store.ll
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

define void @invalid_store(ptr addrspace(2) %p, i16 %value) {
  store i16 %value, ptr addrspace(2) %p, align 2
  ret void
}

!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
