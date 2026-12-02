; REQUIRES: ia16-registered-target
; RUN: llc -mcpu=i8086 -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=FOLD,COMMON
; RUN: llc -mcpu=i8088 -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=FOLD,COMMON
; RUN: llc -mcpu=i80186 -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=FOLD,COMMON
; RUN: llc -mcpu=i80188 -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=FOLD,COMMON
; RUN: llc -mcpu=i80286 -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=FOLD,COMMON
; RUN: llc -mcpu=i8086 -O0 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=UNFOLDED
; RUN: llc -mcpu=i80286 -mattr=+protected-mode -O2 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=UNFOLDED

target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"

declare void @llvm.memcpy.p0.p0.i32(ptr, ptr, i32, i1 immarg)

define void @copy_words(ptr %dst, ptr %src) {
; FOLD-LABEL: copy_words:
; FOLD-NOT: call
; FOLD-DAG: movw 14(%{{bx|si|di}}), %{{[a-z]+}}
; FOLD-DAG: movw %{{[a-z]+}}, 14(%{{bx|si|di}})
; FOLD-DAG: movw 2(%{{bx|si|di}}), %{{[a-z]+}}
; FOLD-DAG: movw %{{[a-z]+}}, 2(%{{bx|si|di}})
; FOLD-NOT: addw
; FOLD: retw
;
; UNFOLDED-LABEL: copy_words:
; UNFOLDED: movw $14,
; UNFOLDED: addw
; UNFOLDED: retw
  call void @llvm.memcpy.p0.p0.i32(ptr align 2 %dst, ptr align 2 %src, i32 16, i1 false)
  ret void
}

define void @copy_zero(ptr %dst, ptr %src) {
; COMMON-LABEL: copy_zero:
; COMMON-NOT: mov{{[bw]}} {{.*}}(
; COMMON-NOT: call
; COMMON: retw
  call void @llvm.memcpy.p0.p0.i32(ptr %dst, ptr %src, i32 0, i1 false)
  ret void
}

define i8 @short_displacements(ptr %base) {
; FOLD-LABEL: short_displacements:
; FOLD-DAG: movb -128(%{{bx|si|di}}),
; FOLD-DAG: movb 127(%{{bx|si|di}}),
; FOLD: retw
;
; UNFOLDED-LABEL: short_displacements:
; UNFOLDED-DAG: movw $-128,
; UNFOLDED-DAG: movw $127,
; UNFOLDED: retw
  %a = getelementptr i8, ptr %base, i16 -128
  %b = getelementptr i8, ptr %base, i16 127
  %x = load i8, ptr %a
  %y = load i8, ptr %b
  %r = xor i8 %x, %y
  ret i8 %r
}

define i8 @long_displacements(ptr %base) {
; COMMON-LABEL: long_displacements:
; COMMON-DAG: movw $-129,
; COMMON-DAG: movw $128,
; COMMON: retw
  %a = getelementptr i8, ptr %base, i16 -129
  %b = getelementptr i8, ptr %base, i16 128
  %x = load i8, ptr %a
  %y = load i8, ptr %b
  %r = xor i8 %x, %y
  ret i8 %r
}

define ptr @shared_address(ptr %base) {
; COMMON-LABEL: shared_address:
; COMMON: movw $17,
; COMMON: addw
; COMMON: movb %{{[a-z]+}}, (%{{bx|si|di}})
; COMMON: retw
  %p = getelementptr i8, ptr %base, i16 17
  store i8 0, ptr %p
  ret ptr %p
}

define void @volatile_copy(ptr %dst, ptr %src) {
; COMMON-LABEL: volatile_copy:
; COMMON: movw $7,
; COMMON: addw
; COMMON: retw
  call void @llvm.memcpy.p0.p0.i32(ptr %dst, ptr %src, i32 8, i1 true)
  ret void
}

define i8 @stack_address(ptr addrspace(3) %base) {
; COMMON-LABEL: stack_address:
; COMMON: movw $17,
; COMMON: addw
; COMMON: movb %ss:(%{{bx|si|di}}),
; COMMON: retw
  %p = getelementptr i8, ptr addrspace(3) %base, i16 17
  %v = load i8, ptr addrspace(3) %p
  ret i8 %v
}
