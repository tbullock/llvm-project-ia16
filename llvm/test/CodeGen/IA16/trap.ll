; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 < %s | FileCheck %s
; A non-resumable trap retains the existing runtime termination policy.
; CHECK-LABEL: terminate:
; CHECK: callw abort
; CHECK-NOT: int3

define void @terminate() addrspace(4) {
  call void @llvm.trap()
  unreachable
}
declare void @llvm.trap()
