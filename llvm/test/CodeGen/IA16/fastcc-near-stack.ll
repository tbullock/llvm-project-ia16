; REQUIRES: ia16-registered-target
; Instruction adjacency ignores CFI metadata; ordinary-frame-cfi.ll checks it.
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -O1 \
; RUN:   -verify-machineinstrs -o - %s | sed '/^[[:space:]]*\.cfi_/d' | FileCheck %s --check-prefix=ASM
; RUN: llc -mtriple=ia16-unknown-none-elf -mcpu=i8086 -O1 \
; RUN:   -stop-after=finalize-isel -o - %s | FileCheck %s --check-prefix=MIR \
; RUN:   --implicit-check-not='$bx'

; LLVM may assign fastcc to internal functions.  IA-16 lowers that convention
; with the same near stack ABI as cdecl: complete word slots, right-to-left
; pushes, caller cleanup, AX:DX result, and the cdecl preserved-register mask.

define internal fastcc i32 @fast_pair(i16 %low, i16 %high) noinline {
; ASM-LABEL: fast_pair:
; ASM:       pushw %bp
; ASM-NEXT:  movw %sp, %bp
; ASM:       movw 4(%bp), %ax
; ASM:       movw 6(%bp), %dx
; ASM:       popw %bp
; ASM-NEXT:  retw
;
; MIR-LABEL: name: fast_pair
; MIR:       fixedStack:
; MIR:       offset: 4, size: 2
; MIR:       offset: 2, size: 2
; MIR:       $ax = COPY
; MIR:       $dx = COPY
; MIR:       RET16 $ax, $dx
  %low32 = zext i16 %low to i32
  %high32 = zext i16 %high to i32
  %shifted = shl i32 %high32, 16
  %pair = or i32 %shifted, %low32
  ret i32 %pair
}

define i32 @caller(i16 %low, i16 %high) {
; ASM-LABEL: caller:
; ASM:       movw 6(%bp), [[HIGH:%[a-z]+]]
; ASM-NEXT:  movw 4(%bp), [[LOW:%[a-z]+]]
; ASM-NEXT:  pushw [[HIGH]]
; ASM-NEXT:  pushw [[LOW]]
; ASM-NEXT:  callw fast_pair
; ASM-NEXT:  addw $4, %sp
; ASM:       retw
;
; MIR:       IA16_CALLpcrel16 @fast_pair, CustomRegMask(
; MIR-SAME:  $bp
; MIR-SAME:  $di
; MIR-SAME:  $es
; MIR-SAME:  $si
; MIR-SAME:  $sp
; MIR-SAME:  $ss
; MIR-SAME:  ), implicit $sp
; MIR:       ADJCALLSTACKUP 4, 0, implicit-def dead $sp, implicit $sp
; MIR:       {{%[0-9]+}}:ia16_gr16 = COPY $ax
; MIR:       {{%[0-9]+}}:ia16_gr16 = COPY $dx
  %result = call fastcc i32 @fast_pair(i16 %low, i16 %high)
  ret i32 %result
}
