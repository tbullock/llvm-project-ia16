; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -O0 -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -mattr=+protected-mode -O0 -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -mattr=+protected-mode -O2 -verify-machineinstrs -filetype=obj %s -o %t.o
; The incoming ABI stack is only word aligned. BP addresses incoming arguments;
; SI addresses aligned locals through SS, independent of DS and dynamic SP.
declare void @consume(ptr addrspace(3))

; Explicit alignment can require realignment without any local objects.
define void @aligned_empty() addrspace(4) alignstack(16) {
; CHECK-LABEL: aligned_empty:
; CHECK: pushw %bp
; CHECK-NEXT: movw %sp, %bp
; CHECK-NEXT: pushw %si
; CHECK-NEXT: andw $-16, %sp
; CHECK-NEXT: movw %sp, %si
; CHECK-NEXT: movw %ss:-2(%bp), %si
; CHECK-NEXT: movw %bp, %sp
; CHECK-NEXT: popw %bp
; CHECK-NEXT: retw
  ret void
}

define i16 @aligned_near(i16 %arg) addrspace(4) noinline {
; CHECK-LABEL: aligned_near:
; CHECK: pushw %bp
; CHECK-NEXT: movw %sp, %bp
; CHECK-NEXT: pushw %si
; CHECK-NEXT: andw $-16, %sp
; CHECK-NEXT: movw %sp, %si
; CHECK: movw 4(%bp),
; CHECK: movw {{.*}}%ss:{{-?[0-9]+}}(%si)
; CHECK: leaw {{-?[0-9]+}}(%si),
; CHECK: callw consume
; CHECK: movw %ss:{{-?[0-9]+}}(%si),
; CHECK: movw %ss:-2(%bp), %si
; CHECK-NEXT: movw %bp, %sp
; CHECK-NEXT: popw %bp
; CHECK-NEXT: retw
  %p = alloca [8 x i16], align 16, addrspace(3)
  store volatile i16 %arg, ptr addrspace(3) %p, align 16
  call void @consume(ptr addrspace(3) %p)
  %v = load volatile i16, ptr addrspace(3) %p, align 16
  ret i16 %v
}

define i16 @aligned_far(i16 %arg) addrspace(5) noinline {
; CHECK-LABEL: aligned_far:
; CHECK: pushw %si
; CHECK-NEXT: andw $-32, %sp
; CHECK-NEXT: movw %sp, %si
; CHECK: movw 6(%bp),
; CHECK: movw %ss:-2(%bp), %si
; CHECK-NEXT: movw %bp, %sp
; CHECK-NEXT: popw %bp
; CHECK-NEXT: lretw
  %p = alloca [16 x i16], align 32, addrspace(3)
  store volatile i16 %arg, ptr addrspace(3) %p, align 32
  call void @consume(ptr addrspace(3) %p)
  %v = load volatile i16, ptr addrspace(3) %p, align 32
  ret i16 %v
}

define i16 @aligned_dynamic(i16 %n) addrspace(4) noinline {
; CHECK-LABEL: aligned_dynamic:
; CHECK: pushw %si
; CHECK-NEXT: andw $-16, %sp
; CHECK-NEXT: movw %sp, %si
; CHECK: callw __ia16_check_stack_extent
; CHECK: movw %ss:{{-?[0-9]+}}(%si),
; CHECK: movw %ss:-2(%bp), %si
; CHECK-NEXT: movw %bp, %sp
; CHECK-NEXT: popw %bp
; CHECK-NEXT: retw
  %p = alloca i16, align 16, addrspace(3)
  store volatile i16 %n, ptr addrspace(3) %p, align 16
  %saved = call ptr @llvm.stacksave.p0()
  %q = alloca i8, i16 %n, align 16, addrspace(3)
  call void @consume(ptr addrspace(3) %q)
  call void @llvm.stackrestore.p0(ptr %saved)
  %v = load volatile i16, ptr addrspace(3) %p, align 16
  ret i16 %v
}
declare ptr @llvm.stacksave.p0()
declare void @llvm.stackrestore.p0(ptr)

; PEI spill slots share the aligned local base, including segment saves.
define void @aligned_preserved() addrspace(4) noinline {
; CHECK-LABEL: aligned_preserved:
; CHECK: movw %sp, %si
; CHECK: movw %di, %ss:{{-?[0-9]+}}(%si)
; CHECK: movw %es, %ss:{{-?[0-9]+}}(%si)
; CHECK: movw %ss:{{-?[0-9]+}}(%si), %es
; CHECK: movw %ss:{{-?[0-9]+}}(%si), %di
; CHECK: movw %ss:-2(%bp), %si
  %p = alloca i16, align 16, addrspace(3)
  call void asm sideeffect "", "~{di},~{es}"()
  call void @consume(ptr addrspace(3) %p)
  ret void
}
