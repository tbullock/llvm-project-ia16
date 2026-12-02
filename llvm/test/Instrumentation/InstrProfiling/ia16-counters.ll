; RUN: opt -passes=instrprof -S %s | FileCheck %s
; RUN: not opt -passes=instrprof -instrprof-atomic-counter-update-all -S %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not opt -passes=instrprof -runtime-counter-relocation -S %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: not opt -passes=instrprof -profile-correlate=binary -S %s -o /dev/null 2>&1 | FileCheck %s --check-prefix=REJECT
; RUN: sed 's/addrspace(4) {/addrspace(4) sanitize_thread {/' %s | not opt -passes=instrprof -disable-output 2>&1 | FileCheck %s --check-prefix=REJECT
; CHECK: @__profc_work = private global [1 x i64] zeroinitializer
; CHECK: load i64
; CHECK: add i64
; CHECK: store i64
; REJECT: IA-16 profiling supports single frontend counter updates only
target triple = "ia16-pc-dos-elf"
target datalayout = "e-P4-p:16:16-i32:16-i64:16-a:0:16-n8:16-S16"
@__profn_work = private constant [4 x i8] c"work"
define void @work() addrspace(4) {
  call void @llvm.instrprof.increment(ptr @__profn_work, i64 0, i32 1, i32 0)
  ret void
}
declare void @llvm.instrprof.increment(ptr, i64, i32, i32)
!llvm.module.flags = !{!0, !1}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-protected-mode", i32 0}
