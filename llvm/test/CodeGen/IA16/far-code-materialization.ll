; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -code-model=large -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=ia16 -code-model=large -O0 -verify-machineinstrs < %s | FileCheck %s
; A runtime address and an addressable constant both name the actual target.
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
declare void @external() addrspace(5)
@saved = global ptr addrspace(5) @external

; CHECK-LABEL: address:
; CHECK-DAG: .reloc {{.*}}, R_386_CODEOFF16, external
; CHECK-DAG: .reloc {{.*}}, R_386_CODESEG16, external
define ptr addrspace(5) @address() addrspace(5) {
  ret ptr addrspace(5) @external
}
; CHECK-LABEL: saved:
; CHECK: .reloc {{.*}}, R_386_CODEOFF16, external
; CHECK: .reloc {{.*}}, R_386_CODESEG16, external
