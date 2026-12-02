; Every legal nonzero native byte/word constant.
; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i8086 -O0 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=CPU8086,ALL
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i80186 -O0 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=CPU186,ALL
; RUN: llc -mtriple=ia16-pc-dos-elf -code-model=small -mcpu=i80286 -O0 -verify-machineinstrs %s -o - | FileCheck %s --check-prefixes=CPU186,ALL
; Native C runtime separately covers O0/O2/Os. Literal i8 here avoids C promotions.
target triple = "ia16-pc-dos-elf"
; CPU8086-LABEL: shl8_1:
; CPU8086: shlb %
; CPU186-LABEL: shl8_1:
; CPU186: shlb %
define i8 @shl8_1(i8 %x) {
  %r = shl i8 %x, 1
  ret i8 %r
}

; CPU8086-LABEL: shl8_2:
; CPU8086: shlb %
; CPU8086: shlb %
; CPU186-LABEL: shl8_2:
; CPU186: shlb $2,
define i8 @shl8_2(i8 %x) {
  %r = shl i8 %x, 2
  ret i8 %r
}

; CPU8086-LABEL: shl8_3:
; CPU8086: shlb %
; CPU8086: shlb %
; CPU8086: shlb %
; CPU186-LABEL: shl8_3:
; CPU186: shlb $3,
define i8 @shl8_3(i8 %x) {
  %r = shl i8 %x, 3
  ret i8 %r
}

; CPU8086-LABEL: shl8_4:
; CPU8086: movb $4, %cl
; CPU8086: shlb %cl,
; CPU186-LABEL: shl8_4:
; CPU186: shlb $4,
define i8 @shl8_4(i8 %x) {
  %r = shl i8 %x, 4
  ret i8 %r
}

; CPU8086-LABEL: shl8_5:
; CPU8086: movb $5, %cl
; CPU8086: shlb %cl,
; CPU186-LABEL: shl8_5:
; CPU186: shlb $5,
define i8 @shl8_5(i8 %x) {
  %r = shl i8 %x, 5
  ret i8 %r
}

; CPU8086-LABEL: shl8_6:
; CPU8086: movb $6, %cl
; CPU8086: shlb %cl,
; CPU186-LABEL: shl8_6:
; CPU186: shlb $6,
define i8 @shl8_6(i8 %x) {
  %r = shl i8 %x, 6
  ret i8 %r
}

; CPU8086-LABEL: shl8_7:
; CPU8086: movb $7, %cl
; CPU8086: shlb %cl,
; CPU186-LABEL: shl8_7:
; CPU186: shlb $7,
define i8 @shl8_7(i8 %x) {
  %r = shl i8 %x, 7
  ret i8 %r
}

; CPU8086-LABEL: lshr8_1:
; CPU8086: shrb %
; CPU186-LABEL: lshr8_1:
; CPU186: shrb %
define i8 @lshr8_1(i8 %x) {
  %r = lshr i8 %x, 1
  ret i8 %r
}

; CPU8086-LABEL: lshr8_2:
; CPU8086: shrb %
; CPU8086: shrb %
; CPU186-LABEL: lshr8_2:
; CPU186: shrb $2,
define i8 @lshr8_2(i8 %x) {
  %r = lshr i8 %x, 2
  ret i8 %r
}

; CPU8086-LABEL: lshr8_3:
; CPU8086: shrb %
; CPU8086: shrb %
; CPU8086: shrb %
; CPU186-LABEL: lshr8_3:
; CPU186: shrb $3,
define i8 @lshr8_3(i8 %x) {
  %r = lshr i8 %x, 3
  ret i8 %r
}

; CPU8086-LABEL: lshr8_4:
; CPU8086: movb $4, %cl
; CPU8086: shrb %cl,
; CPU186-LABEL: lshr8_4:
; CPU186: shrb $4,
define i8 @lshr8_4(i8 %x) {
  %r = lshr i8 %x, 4
  ret i8 %r
}

; CPU8086-LABEL: lshr8_5:
; CPU8086: movb $5, %cl
; CPU8086: shrb %cl,
; CPU186-LABEL: lshr8_5:
; CPU186: shrb $5,
define i8 @lshr8_5(i8 %x) {
  %r = lshr i8 %x, 5
  ret i8 %r
}

; CPU8086-LABEL: lshr8_6:
; CPU8086: movb $6, %cl
; CPU8086: shrb %cl,
; CPU186-LABEL: lshr8_6:
; CPU186: shrb $6,
define i8 @lshr8_6(i8 %x) {
  %r = lshr i8 %x, 6
  ret i8 %r
}

; CPU8086-LABEL: lshr8_7:
; CPU8086: movb $7, %cl
; CPU8086: shrb %cl,
; CPU186-LABEL: lshr8_7:
; CPU186: shrb $7,
define i8 @lshr8_7(i8 %x) {
  %r = lshr i8 %x, 7
  ret i8 %r
}

; CPU8086-LABEL: ashr8_1:
; CPU8086: sarb %
; CPU186-LABEL: ashr8_1:
; CPU186: sarb %
define i8 @ashr8_1(i8 %x) {
  %r = ashr i8 %x, 1
  ret i8 %r
}

; CPU8086-LABEL: ashr8_2:
; CPU8086: sarb %
; CPU8086: sarb %
; CPU186-LABEL: ashr8_2:
; CPU186: sarb $2,
define i8 @ashr8_2(i8 %x) {
  %r = ashr i8 %x, 2
  ret i8 %r
}

; CPU8086-LABEL: ashr8_3:
; CPU8086: sarb %
; CPU8086: sarb %
; CPU8086: sarb %
; CPU186-LABEL: ashr8_3:
; CPU186: sarb $3,
define i8 @ashr8_3(i8 %x) {
  %r = ashr i8 %x, 3
  ret i8 %r
}

; CPU8086-LABEL: ashr8_4:
; CPU8086: movb $4, %cl
; CPU8086: sarb %cl,
; CPU186-LABEL: ashr8_4:
; CPU186: sarb $4,
define i8 @ashr8_4(i8 %x) {
  %r = ashr i8 %x, 4
  ret i8 %r
}

; CPU8086-LABEL: ashr8_5:
; CPU8086: movb $5, %cl
; CPU8086: sarb %cl,
; CPU186-LABEL: ashr8_5:
; CPU186: sarb $5,
define i8 @ashr8_5(i8 %x) {
  %r = ashr i8 %x, 5
  ret i8 %r
}

; CPU8086-LABEL: ashr8_6:
; CPU8086: movb $6, %cl
; CPU8086: sarb %cl,
; CPU186-LABEL: ashr8_6:
; CPU186: sarb $6,
define i8 @ashr8_6(i8 %x) {
  %r = ashr i8 %x, 6
  ret i8 %r
}

; CPU8086-LABEL: ashr8_7:
; CPU8086: movb $7, %cl
; CPU8086: sarb %cl,
; CPU186-LABEL: ashr8_7:
; CPU186: sarb $7,
define i8 @ashr8_7(i8 %x) {
  %r = ashr i8 %x, 7
  ret i8 %r
}

; CPU8086-LABEL: shl16_1:
; CPU8086: shlw %
; CPU186-LABEL: shl16_1:
; CPU186: shlw %
define i16 @shl16_1(i16 %x) {
  %r = shl i16 %x, 1
  ret i16 %r
}

; CPU8086-LABEL: shl16_2:
; CPU8086: shlw %
; CPU8086: shlw %
; CPU186-LABEL: shl16_2:
; CPU186: shlw $2,
define i16 @shl16_2(i16 %x) {
  %r = shl i16 %x, 2
  ret i16 %r
}

; CPU8086-LABEL: shl16_3:
; CPU8086: shlw %
; CPU8086: shlw %
; CPU8086: shlw %
; CPU186-LABEL: shl16_3:
; CPU186: shlw $3,
define i16 @shl16_3(i16 %x) {
  %r = shl i16 %x, 3
  ret i16 %r
}

; CPU8086-LABEL: shl16_4:
; CPU8086: movb $4, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_4:
; CPU186: shlw $4,
define i16 @shl16_4(i16 %x) {
  %r = shl i16 %x, 4
  ret i16 %r
}

; CPU8086-LABEL: shl16_5:
; CPU8086: movb $5, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_5:
; CPU186: shlw $5,
define i16 @shl16_5(i16 %x) {
  %r = shl i16 %x, 5
  ret i16 %r
}

; CPU8086-LABEL: shl16_6:
; CPU8086: movb $6, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_6:
; CPU186: shlw $6,
define i16 @shl16_6(i16 %x) {
  %r = shl i16 %x, 6
  ret i16 %r
}

; CPU8086-LABEL: shl16_7:
; CPU8086: movb $7, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_7:
; CPU186: shlw $7,
define i16 @shl16_7(i16 %x) {
  %r = shl i16 %x, 7
  ret i16 %r
}

; CPU8086-LABEL: shl16_8:
; CPU8086: movb $8, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_8:
; CPU186: shlw $8,
define i16 @shl16_8(i16 %x) {
  %r = shl i16 %x, 8
  ret i16 %r
}

; CPU8086-LABEL: shl16_9:
; CPU8086: movb $9, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_9:
; CPU186: shlw $9,
define i16 @shl16_9(i16 %x) {
  %r = shl i16 %x, 9
  ret i16 %r
}

; CPU8086-LABEL: shl16_10:
; CPU8086: movb $10, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_10:
; CPU186: shlw $10,
define i16 @shl16_10(i16 %x) {
  %r = shl i16 %x, 10
  ret i16 %r
}

; CPU8086-LABEL: shl16_11:
; CPU8086: movb $11, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_11:
; CPU186: shlw $11,
define i16 @shl16_11(i16 %x) {
  %r = shl i16 %x, 11
  ret i16 %r
}

; CPU8086-LABEL: shl16_12:
; CPU8086: movb $12, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_12:
; CPU186: shlw $12,
define i16 @shl16_12(i16 %x) {
  %r = shl i16 %x, 12
  ret i16 %r
}

; CPU8086-LABEL: shl16_13:
; CPU8086: movb $13, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_13:
; CPU186: shlw $13,
define i16 @shl16_13(i16 %x) {
  %r = shl i16 %x, 13
  ret i16 %r
}

; CPU8086-LABEL: shl16_14:
; CPU8086: movb $14, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_14:
; CPU186: shlw $14,
define i16 @shl16_14(i16 %x) {
  %r = shl i16 %x, 14
  ret i16 %r
}

; CPU8086-LABEL: shl16_15:
; CPU8086: movb $15, %cl
; CPU8086: shlw %cl,
; CPU186-LABEL: shl16_15:
; CPU186: shlw $15,
define i16 @shl16_15(i16 %x) {
  %r = shl i16 %x, 15
  ret i16 %r
}

; CPU8086-LABEL: lshr16_1:
; CPU8086: shrw %
; CPU186-LABEL: lshr16_1:
; CPU186: shrw %
define i16 @lshr16_1(i16 %x) {
  %r = lshr i16 %x, 1
  ret i16 %r
}

; CPU8086-LABEL: lshr16_2:
; CPU8086: shrw %
; CPU8086: shrw %
; CPU186-LABEL: lshr16_2:
; CPU186: shrw $2,
define i16 @lshr16_2(i16 %x) {
  %r = lshr i16 %x, 2
  ret i16 %r
}

; CPU8086-LABEL: lshr16_3:
; CPU8086: shrw %
; CPU8086: shrw %
; CPU8086: shrw %
; CPU186-LABEL: lshr16_3:
; CPU186: shrw $3,
define i16 @lshr16_3(i16 %x) {
  %r = lshr i16 %x, 3
  ret i16 %r
}

; CPU8086-LABEL: lshr16_4:
; CPU8086: movb $4, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_4:
; CPU186: shrw $4,
define i16 @lshr16_4(i16 %x) {
  %r = lshr i16 %x, 4
  ret i16 %r
}

; CPU8086-LABEL: lshr16_5:
; CPU8086: movb $5, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_5:
; CPU186: shrw $5,
define i16 @lshr16_5(i16 %x) {
  %r = lshr i16 %x, 5
  ret i16 %r
}

; CPU8086-LABEL: lshr16_6:
; CPU8086: movb $6, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_6:
; CPU186: shrw $6,
define i16 @lshr16_6(i16 %x) {
  %r = lshr i16 %x, 6
  ret i16 %r
}

; CPU8086-LABEL: lshr16_7:
; CPU8086: movb $7, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_7:
; CPU186: shrw $7,
define i16 @lshr16_7(i16 %x) {
  %r = lshr i16 %x, 7
  ret i16 %r
}

; ALL-LABEL: lshr16_8:
; ALL: movb 5(%bp), %al
; ALL-NEXT: movb $0, %ah
; ALL: retw
define i16 @lshr16_8(i16 %x) {
  %r = lshr i16 %x, 8
  ret i16 %r
}

; CPU8086-LABEL: lshr16_9:
; CPU8086: movb $9, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_9:
; CPU186: shrw $9,
define i16 @lshr16_9(i16 %x) {
  %r = lshr i16 %x, 9
  ret i16 %r
}

; CPU8086-LABEL: lshr16_10:
; CPU8086: movb $10, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_10:
; CPU186: shrw $10,
define i16 @lshr16_10(i16 %x) {
  %r = lshr i16 %x, 10
  ret i16 %r
}

; CPU8086-LABEL: lshr16_11:
; CPU8086: movb $11, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_11:
; CPU186: shrw $11,
define i16 @lshr16_11(i16 %x) {
  %r = lshr i16 %x, 11
  ret i16 %r
}

; CPU8086-LABEL: lshr16_12:
; CPU8086: movb $12, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_12:
; CPU186: shrw $12,
define i16 @lshr16_12(i16 %x) {
  %r = lshr i16 %x, 12
  ret i16 %r
}

; CPU8086-LABEL: lshr16_13:
; CPU8086: movb $13, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_13:
; CPU186: shrw $13,
define i16 @lshr16_13(i16 %x) {
  %r = lshr i16 %x, 13
  ret i16 %r
}

; CPU8086-LABEL: lshr16_14:
; CPU8086: movb $14, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_14:
; CPU186: shrw $14,
define i16 @lshr16_14(i16 %x) {
  %r = lshr i16 %x, 14
  ret i16 %r
}

; CPU8086-LABEL: lshr16_15:
; CPU8086: movb $15, %cl
; CPU8086: shrw %cl,
; CPU186-LABEL: lshr16_15:
; CPU186: shrw $15,
define i16 @lshr16_15(i16 %x) {
  %r = lshr i16 %x, 15
  ret i16 %r
}

; CPU8086-LABEL: ashr16_1:
; CPU8086: sarw %
; CPU186-LABEL: ashr16_1:
; CPU186: sarw %
define i16 @ashr16_1(i16 %x) {
  %r = ashr i16 %x, 1
  ret i16 %r
}

; CPU8086-LABEL: ashr16_2:
; CPU8086: sarw %
; CPU8086: sarw %
; CPU186-LABEL: ashr16_2:
; CPU186: sarw $2,
define i16 @ashr16_2(i16 %x) {
  %r = ashr i16 %x, 2
  ret i16 %r
}

; CPU8086-LABEL: ashr16_3:
; CPU8086: sarw %
; CPU8086: sarw %
; CPU8086: sarw %
; CPU186-LABEL: ashr16_3:
; CPU186: sarw $3,
define i16 @ashr16_3(i16 %x) {
  %r = ashr i16 %x, 3
  ret i16 %r
}

; CPU8086-LABEL: ashr16_4:
; CPU8086: movb $4, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_4:
; CPU186: sarw $4,
define i16 @ashr16_4(i16 %x) {
  %r = ashr i16 %x, 4
  ret i16 %r
}

; CPU8086-LABEL: ashr16_5:
; CPU8086: movb $5, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_5:
; CPU186: sarw $5,
define i16 @ashr16_5(i16 %x) {
  %r = ashr i16 %x, 5
  ret i16 %r
}

; CPU8086-LABEL: ashr16_6:
; CPU8086: movb $6, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_6:
; CPU186: sarw $6,
define i16 @ashr16_6(i16 %x) {
  %r = ashr i16 %x, 6
  ret i16 %r
}

; CPU8086-LABEL: ashr16_7:
; CPU8086: movb $7, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_7:
; CPU186: sarw $7,
define i16 @ashr16_7(i16 %x) {
  %r = ashr i16 %x, 7
  ret i16 %r
}

; ALL-LABEL: ashr16_8:
; ALL: movb 5(%bp), %al
; ALL-NEXT: movb $0, %ah
; ALL-NEXT: movw $128, %cx
; ALL-NEXT: xorw %cx, %ax
; ALL-NEXT: subw %cx, %ax
; ALL: retw
define i16 @ashr16_8(i16 %x) {
  %r = ashr i16 %x, 8
  ret i16 %r
}

; CPU8086-LABEL: ashr16_9:
; CPU8086: movb $9, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_9:
; CPU186: sarw $9,
define i16 @ashr16_9(i16 %x) {
  %r = ashr i16 %x, 9
  ret i16 %r
}

; CPU8086-LABEL: ashr16_10:
; CPU8086: movb $10, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_10:
; CPU186: sarw $10,
define i16 @ashr16_10(i16 %x) {
  %r = ashr i16 %x, 10
  ret i16 %r
}

; CPU8086-LABEL: ashr16_11:
; CPU8086: movb $11, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_11:
; CPU186: sarw $11,
define i16 @ashr16_11(i16 %x) {
  %r = ashr i16 %x, 11
  ret i16 %r
}

; CPU8086-LABEL: ashr16_12:
; CPU8086: movb $12, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_12:
; CPU186: sarw $12,
define i16 @ashr16_12(i16 %x) {
  %r = ashr i16 %x, 12
  ret i16 %r
}

; CPU8086-LABEL: ashr16_13:
; CPU8086: movb $13, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_13:
; CPU186: sarw $13,
define i16 @ashr16_13(i16 %x) {
  %r = ashr i16 %x, 13
  ret i16 %r
}

; CPU8086-LABEL: ashr16_14:
; CPU8086: movb $14, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_14:
; CPU186: sarw $14,
define i16 @ashr16_14(i16 %x) {
  %r = ashr i16 %x, 14
  ret i16 %r
}

; CPU8086-LABEL: ashr16_15:
; CPU8086: movb $15, %cl
; CPU8086: sarw %cl,
; CPU186-LABEL: ashr16_15:
; CPU186: sarw $15,
define i16 @ashr16_15(i16 %x) {
  %r = ashr i16 %x, 15
  ret i16 %r
}
