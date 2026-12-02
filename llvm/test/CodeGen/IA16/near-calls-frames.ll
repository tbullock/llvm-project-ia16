; REQUIRES: ia16-registered-target
; Instruction adjacency ignores CFI metadata; ordinary-frame-cfi.ll checks it.
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -O1 \
; RUN:   -verify-machineinstrs -o - %s | sed '/^[[:space:]]*\.cfi_/d' | FileCheck %s --check-prefix=ASM
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -O0 \
; RUN:   -verify-machineinstrs -filetype=obj -o %t.o %s
; RUN: llvm-objdump -d --triple=ia16-unknown-none-elf --mcpu=i8086 %t.o \
; RUN:   | FileCheck %s --check-prefix=OBJ

; Near cdecl arguments occupy complete words and are pushed right-to-left.
; The caller removes exactly the argument bytes after direct and indirect
; calls.  Fixed and dynamic frames restore SP from BP on every return path.

declare i16 @callee(i16, i16)
declare i16 @dynamic_sink(ptr, i16)

define i16 @direct_call(i16 %left, i16 %right) {
; ASM-LABEL: direct_call:
; ASM:       callw callee
; ASM-NEXT:  addw $4, %sp
; ASM:       retw
  %result = call i16 @callee(i16 %left, i16 %right)
  ret i16 %result
}

define i16 @indirect_call(ptr addrspace(4) %function, i16 %left, i16 %right) {
; ASM-LABEL: indirect_call:
; ASM:       callw *%
; ASM-NEXT:  addw $4, %sp
; ASM:       retw
  %result = call i16 %function(i16 %left, i16 %right)
  ret i16 %result
}

define i16 @nested_calls(i16 %value) {
; ASM-LABEL: nested_calls:
; ASM:       callw callee
; ASM-NEXT:  addw $4, %sp
; ASM:       callw callee
; ASM-NEXT:  addw $4, %sp
; ASM:       retw
  %first = call i16 @callee(i16 %value, i16 1)
  %second = call i16 @callee(i16 %first, i16 2)
  ret i16 %second
}

define i16 @recursive_call(i16 %count) noinline optnone {
; ASM-LABEL: recursive_call:
; ASM:       callw recursive_call
; ASM-NEXT:  addw $2, %sp
; ASM:       popw %bp
; ASM-NEXT:  retw
entry:
  %done = icmp eq i16 %count, 0
  br i1 %done, label %base, label %step
base:
  ret i16 7
step:
  %next = sub i16 %count, 1
  %inner = call i16 @recursive_call(i16 %next)
  %sum = add i16 %count, %inner
  ret i16 %sum
}

declare void @touch(ptr)

define i16 @fixed_frame(i16 %value) noinline optnone {
; ASM-LABEL: fixed_frame:
; ASM:       pushw %bp
; ASM-NEXT:  movw %sp, %bp
; ASM:       subw $4, %sp
; ASM:       callw callee
; ASM:       movw %bp, %sp
; ASM-NEXT:  popw %bp
; ASM-NEXT:  retw
  %slots = alloca [2 x i16], align 2
  %slot = getelementptr [2 x i16], ptr %slots, i16 0, i16 0
  %other = getelementptr [2 x i16], ptr %slots, i16 0, i16 1
  store volatile i16 %value, ptr %slot, align 2
  store volatile i16 9, ptr %other, align 2
  call void @touch(ptr %slots)
  %kept = load volatile i16, ptr %slot, align 2
  %result = call i16 @callee(i16 %kept, i16 3)
  store volatile i16 %result, ptr %slot, align 2
  %final = load volatile i16, ptr %slot, align 2
  ret i16 %final
}

define i16 @dynamic_frame(i16 %size, i16 %value) noinline {
; ASM-LABEL: dynamic_frame:
; ASM:       pushw %bp
; ASM-NEXT:  movw %sp, %bp
; ASM:       movw $1,
; ASM:       addw
; ASM:       movw $-2,
; ASM:       andw
; ASM:       subw
; ASM:       movw {{%[a-z]+}}, %sp
; ASM:       callw dynamic_sink
; ASM-NEXT:  addw $4, %sp
; ASM:       movw %bp, %sp
; ASM-NEXT:  popw %bp
; ASM-NEXT:  retw
  %storage = alloca i8, i16 %size, align 2
  call void @llvm.lifetime.start.p0(i64 -1, ptr %storage)
  %byte = trunc i16 %value to i8
  store volatile i8 %byte, ptr %storage, align 2
  %result = call i16 @dynamic_sink(ptr %storage, i16 %size)
  %saved = load volatile i8, ptr %storage, align 2
  call void @llvm.lifetime.end.p0(i64 -1, ptr %storage)
  %extended = zext i8 %saved to i16
  %sum = add i16 %result, %extended
  ret i16 %sum
}

declare void @llvm.lifetime.start.p0(i64 immarg, ptr nocapture)
declare void @llvm.lifetime.end.p0(i64 immarg, ptr nocapture)

; OBJ-LABEL: <direct_call>:
; OBJ:       callw
; OBJ:       addw $0x4, %sp
; OBJ:       retw
; OBJ-LABEL: <indirect_call>:
; OBJ:       callw *%
; OBJ:       addw $0x4, %sp
; OBJ:       retw
; OBJ-LABEL: <recursive_call>:
; OBJ:       callw
; OBJ:       addw $0x2, %sp
; OBJ:       retw
; OBJ-LABEL: <dynamic_frame>:
; OBJ:       movw $0xfffe,
; OBJ-NEXT:  andw
; OBJ:       callw
; OBJ:       addw $0x4, %sp
; OBJ:       movw %bp, %sp
; OBJ:       retw
