; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O0 -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O2 -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i8086 -O2 -verify-machineinstrs -filetype=obj %s -o %t.o
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-pc-dos-elf"

declare void @fill(ptr addrspace(3), ptr addrspace(3))
; CHECK-LABEL: selected_ss:
; CHECK: movw %ss:(%{{(bx|si|di)}})
define i16 @selected_ss(i1 %which) {
  %a = alloca i16, align 2, addrspace(3)
  %b = alloca i16, align 2, addrspace(3)
  call void @fill(ptr addrspace(3) %a, ptr addrspace(3) %b)
  %p = select i1 %which, ptr addrspace(3) %a, ptr addrspace(3) %b
  %v = load volatile i16, ptr addrspace(3) %p, align 2
  ret i16 %v
}
; CHECK-LABEL: phi_ss:
; CHECK: movw %ss:(%{{(bx|si|di)}})
define i16 @phi_ss(i1 %which) {
  %a = alloca i16, align 2, addrspace(3)
  %b = alloca i16, align 2, addrspace(3)
  call void @fill(ptr addrspace(3) %a, ptr addrspace(3) %b)
  br i1 %which, label %left, label %right
left:
  br label %join
right:
  br label %join
join:
  %p = phi ptr addrspace(3) [%a, %left], [%b, %right]
  %v = load volatile i16, ptr addrspace(3) %p, align 2
  ret i16 %v
}
; Both words of load/store must retain SS through a non-frame pointer.
; CHECK-LABEL: wide_ss:
; CHECK-COUNT-4: movw {{.*}}%ss:{{-?[0-9]*}}(%{{(bx|si|di)}})
define i32 @wide_ss(ptr addrspace(3) %p, i32 %new) {
  %old = load volatile i32, ptr addrspace(3) %p, align 2
  store volatile i32 %new, ptr addrspace(3) %p, align 2
  ret i32 %old
}
; Byte and odd word offsets must retain the same provenance.
; CHECK-LABEL: odd_ss:
; The unaligned word load is legally split into two byte loads on this target;
; count the store and both loads, all through SS and non-BP addresses.
; CHECK-COUNT-3: movb {{.*}}%ss:(%{{(bx|si|di)}})
define i16 @odd_ss(ptr addrspace(3) %p, i8 %new) {
  store volatile i8 %new, ptr addrspace(3) %p, align 1
  %odd = getelementptr i8, ptr addrspace(3) %p, i16 1
  %v = load volatile i16, ptr addrspace(3) %odd, align 1
  ret i16 %v
}

; CHECK-LABEL: selected_ss_far:
; CHECK: movw %ss:(%{{(bx|si|di)}})
declare void @fill_far(ptr addrspace(1), ptr addrspace(1))
define i16 @selected_ss_far(i1 %which) {
  %a = alloca i16, align 2, addrspace(3)
  %b = alloca i16, align 2, addrspace(3)
  %af = addrspacecast ptr addrspace(3) %a to ptr addrspace(1)
  %bf = addrspacecast ptr addrspace(3) %b to ptr addrspace(1)
  call void @fill_far(ptr addrspace(1) %af, ptr addrspace(1) %bf)
  %av = load i16, ptr addrspace(1) %af, align 2
  %bv = load i16, ptr addrspace(1) %bf, align 2
  %value = select i1 %which, i16 %av, i16 %bv
  ret i16 %value
}
