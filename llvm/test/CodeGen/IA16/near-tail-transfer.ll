; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -verify-machineinstrs < %s | FileCheck %s
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8088 -verify-machineinstrs -filetype=obj < %s -o %t.88.o
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i80186 -verify-machineinstrs -filetype=obj < %s -o %t.186.o
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i80188 -verify-machineinstrs -filetype=obj < %s -o %t.188.o
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i80286 -verify-machineinstrs -filetype=obj < %s -o %t.286.o
; RUN: llc -mtriple=ia16-unknown-none-elf -stop-after=prolog-epilog -verify-machineinstrs < %s | FileCheck %s --check-prefix=MIR

declare i16 @pair(i16, i16)
declare i16 @one(i16)
declare void @none()
declare fastcc i32 @wide(i32)
declare signext i8 @byte(i8 signext)

; Reuse the original slots, without pushes, CALLSEQ or a second return address.
define i16 @swap(i16 %a, i16 %b) {
; CHECK-LABEL: swap:
; CHECK: movw 4(%bp), [[A:%[a-z]+]]
; CHECK: movw 6(%bp), [[B:%[a-z]+]]
; CHECK: movw [[B]], 4(%bp)
; CHECK: movw [[A]], 6(%bp)
; CHECK: popw %bp
; CHECK-NEXT: jmp pair
; MIR-LABEL: name: swap
; MIR: fixedStack:
; MIR: isImmutable: false
; MIR: IA16_TCRETURN @pair, implicit $sp
  %v = tail call i16 @pair(i16 %b, i16 %a)
  ret i16 %v
}

define i16 @smaller(i16 %a, i16 %b) {
; CHECK-LABEL: smaller:
; CHECK: popw %bp
; CHECK-NEXT: jmp one
  %v = tail call i16 @one(i16 %b)
  ret i16 %v
}

define void @zero() {
; CHECK-LABEL: zero:
; CHECK: jmp none
  tail call void @none()
  ret void
}

define fastcc i32 @wide_wrapper(i32 %a) {
; CHECK-LABEL: wide_wrapper:
; CHECK: popw %bp
; CHECK-NEXT: jmp wide
  %v = tail call fastcc i32 @wide(i32 %a)
  ret i32 %v
}

define signext i8 @byte_wrapper(i8 signext %a) {
; CHECK-LABEL: byte_wrapper:
; CHECK: popw %bp
; CHECK-NEXT: jmp byte
  %v = tail call signext i8 @byte(i8 signext %a)
  ret i8 %v
}

; Near C and Fast use the same stack and preserved-register ABI.
define fastcc i16 @cross_cc(i16 %a) {
; CHECK-LABEL: cross_cc:
; CHECK: jmp one
  %v = tail call i16 @one(i16 %a)
  ret i16 %v
}

; Neither an optional hint nor a legalized word result proves eligibility.
define i16 @larger(i16 %a) {
; CHECK-LABEL: larger:
; CHECK: callw pair
; CHECK: retw
  %v = tail call i16 @pair(i16 %a, i16 7)
  ret i16 %v
}

define i16 @indirect(ptr addrspace(4) %f, i16 %a) {
; CHECK-LABEL: indirect:
; CHECK: callw *
; CHECK: retw
  %v = tail call i16 %f(i16 %a)
  ret i16 %v
}

define i16 @vararg_caller(i16 %a, ...) {
; CHECK-LABEL: vararg_caller:
; CHECK: callw one
; CHECK: retw
  %v = tail call i16 @one(i16 %a)
  ret i16 %v
}

declare i16 @vararg_target(i16, ...)
define i16 @vararg_callee(i16 %a) {
; CHECK-LABEL: vararg_callee:
; CHECK: callw vararg_target
; CHECK: retw
  %v = tail call i16 (i16, ...) @vararg_target(i16 %a)
  ret i16 %v
}

declare x86_stdcallcc i16 @pop_target(i16)
define i16 @callee_pop(i16 %a) {
; CHECK-LABEL: callee_pop:
; CHECK: callw pop_target
; CHECK: retw
  %v = tail call x86_stdcallcc i16 @pop_target(i16 %a)
  ret i16 %v
}

define x86_stdcallcc i16 @caller_pop(i16 %a) {
; CHECK-LABEL: caller_pop:
; CHECK: callw one
; CHECK: retw $2
  %v = tail call i16 @one(i16 %a)
  ret i16 %v
}

declare zeroext i8 @unsigned_byte(i8)
define signext i8 @extension_mismatch(i8 %a) {
; CHECK-LABEL: extension_mismatch:
; CHECK: callw unsigned_byte
; CHECK: retw
  %v = tail call zeroext i8 @unsigned_byte(i8 %a)
  ret i8 %v
}

declare i16 @stack_pointer(ptr addrspace(3))
define i16 @ss_argument(ptr addrspace(3) %p) {
; CHECK-LABEL: ss_argument:
; CHECK: callw stack_pointer
; CHECK: retw
  %v = tail call i16 @stack_pointer(ptr addrspace(3) %p)
  ret i16 %v
}

declare ptr addrspace(3) @ss_result()
define ptr addrspace(3) @ss_return() {
; CHECK-LABEL: ss_return:
; CHECK: callw ss_result
; CHECK: retw
  %v = tail call ptr addrspace(3) @ss_result()
  ret ptr addrspace(3) %v
}

declare {i16, i16} @aggregate()
define {i16, i16} @aggregate_return() {
; CHECK-LABEL: aggregate_return:
; CHECK: callw aggregate
; CHECK: retw
  %v = tail call {i16, i16} @aggregate()
  ret {i16, i16} %v
}

declare void @hidden(ptr sret(i16))
define void @sret_wrapper(ptr sret(i16) %p) {
; CHECK-LABEL: sret_wrapper:
; CHECK: callw hidden
; CHECK: retw
  tail call void @hidden(ptr sret(i16) %p)
  ret void
}

declare i16 @byval_target(ptr byval(i16))
define i16 @byval_wrapper(ptr byval(i16) %p) {
; CHECK-LABEL: byval_wrapper:
; CHECK: callw byval_target
; CHECK: retw
  %v = tail call i16 @byval_target(ptr byval(i16) %p)
  ret i16 %v
}

@escaped = global ptr null
define i16 @escape(i16 %a) {
; CHECK-LABEL: escape:
; CHECK: callw one
; CHECK: retw
  %local = alloca i16
  store ptr %local, ptr @escaped
  %v = tail call i16 @one(i16 %a)
  ret i16 %v
}

define i16 @dynamic(i16 %a) {
; CHECK-LABEL: dynamic:
; CHECK: callw one
; CHECK: retw
  %local = alloca i8, i16 %a
  store ptr %local, ptr @escaped
  %v = tail call i16 @one(i16 %a)
  ret i16 %v
}

declare i16 @far_target(i16) addrspace(5)
define i16 @near_to_far(i16 %a) {
; CHECK-LABEL: near_to_far:
; CHECK: .byte 154
; CHECK: retw
  %v = tail call addrspace(5) i16 @far_target(i16 %a)
  ret i16 %v
}

define i16 @far_to_near(i16 %a) addrspace(5) {
; CHECK-LABEL: far_to_near:
; CHECK: callw one
; CHECK: lretw
  %v = tail call i16 @one(i16 %a)
  ret i16 %v
}

define i16 @required(i16 %a) {
; CHECK-LABEL: required:
; CHECK: jmp one
  %v = musttail call i16 @one(i16 %a)
  ret i16 %v
}

define i16 @conditional(i16 %a, i16 %b) {
; CHECK-LABEL: conditional:
; CHECK: jmp pair
; CHECK: retw
  %test = icmp eq i16 %a, 0
  br i1 %test, label %plain, label %transfer
transfer:
  %v = tail call i16 @pair(i16 %b, i16 %a)
  ret i16 %v
plain:
  ret i16 42
}

declare x86_regcallcc i16 @register_target(i16)
define i16 @register_cc(i16 %a) {
; CHECK-LABEL: register_cc:
; CHECK: callw register_target
; CHECK: retw
  %v = tail call x86_regcallcc i16 @register_target(i16 %a)
  ret i16 %v
}

define i16 @different_result(i32 %a) {
; CHECK-LABEL: different_result:
; CHECK: callw wide
; CHECK: retw
  %v = tail call fastcc i32 @wide(i32 %a)
  %r = trunc i32 %v to i16
  ret i16 %r
}

define void @interrupt_return() "ia16-interrupt" {
; CHECK-LABEL: interrupt_return:
; CHECK: callw none
; CHECK: iretw
  tail call void @none()
  ret void
}
