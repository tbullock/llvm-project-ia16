; REQUIRES: ia16-registered-target
; Private checked32 libcall ABI: native i16 status cell in caller SS.
; Library implementation and runtime closure are separate from this lowering test.
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=NEAR
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=large -mcpu=i8086 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=FAR
; Keep both results live, separating checked arithmetic from pointer validity.
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
declare {i32,i1} @llvm.smul.with.overflow.i32(i32,i32)
; NEAR-LABEL: checked_product:
; NEAR: movw $0, [[NEARZERO:%[a-z]+]]
; NEAR-NEXT: movw [[NEARZERO]], [[NEARCELL:-[0-9]+]](%bp)
; NEAR-NEXT: leaw [[NEARCELL]](%bp), [[NEARADDR:%[a-z]+]]
; NEAR: pushw [[NEARADDR]]
; NEAR: callw __mulosi4
; NEAR: addw $10, %sp
; NEAR-NEXT: movw [[NEARCELL]](%bp), {{%[a-z]+}}
; FAR-LABEL: checked_product:
; FAR: movw $0, [[FARZERO:%[a-z]+]]
; FAR-NEXT: movw [[FARZERO]], [[FARCELL:-[0-9]+]](%bp)
; FAR-NEXT: leaw [[FARCELL]](%bp), [[FARADDR:%[a-z]+]]
; FAR: pushw [[FARADDR]]
; FAR: .reloc {{.*}}, R_386_16, __mulosi4
; FAR: addw $10, %sp
; FAR-NEXT: movw [[FARCELL]](%bp), {{%[a-z]+}}
define i32 @checked_product(i32 %a,i32 %b,ptr %overflow) {
  %pair=call {i32,i1} @llvm.smul.with.overflow.i32(i32 %a,i32 %b)
  %product=extractvalue {i32,i1} %pair,0
  %flag=extractvalue {i32,i1} %pair,1
  %byte=zext i1 %flag to i8
  store i8 %byte,ptr %overflow
  ret i32 %product
}
