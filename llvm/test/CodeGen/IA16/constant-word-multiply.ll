; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,MUL,TUNED
; RUN: llc -mtriple=ia16 -mcpu=i8088 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,SHIFT,TUNED
; RUN: llc -mtriple=ia16 -mcpu=i80186 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,MUL,TUNED
; RUN: llc -mtriple=ia16 -mcpu=i80188 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,MUL,TUNED
; RUN: llc -mtriple=ia16 -mcpu=i80286 -O2 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,MUL,TUNED
; RUN: llc -mtriple=ia16 -mcpu=i8086 -O0 -verify-machineinstrs < %s | FileCheck %s --check-prefixes=CHECK,MUL,NOOPT

; Check speed and size functions in the same module and subtarget.
define i16 @five(i16 %x) {
; CHECK-LABEL: five:
; SHIFT-NOT: mulw
; SHIFT: shlw %{{[a-z]+}}
; SHIFT: shlw %{{[a-z]+}}
; SHIFT: addw
; SHIFT-NOT: mulw
; MUL: mulw
; CHECK: retw
  %product = mul i16 %x, 5
  ret i16 %product
}

define i16 @five_size(i16 %x) optsize {
; CHECK-LABEL: five_size:
; CHECK: mulw
; CHECK: retw
  %product = mul i16 %x, 5
  ret i16 %product
}

define i16 @nine_min_size(i16 %x) minsize {
; CHECK-LABEL: nine_min_size:
; CHECK: mulw
; CHECK: retw
  %product = mul i16 %x, 9
  ret i16 %product
}

define i16 @negative_nine(i16 %x) {
; CHECK-LABEL: negative_nine:
; SHIFT-NOT: mulw
; SHIFT: shlw %{{[a-z]+}}
; SHIFT: shlw %{{[a-z]+}}
; SHIFT: shlw %{{[a-z]+}}
; SHIFT: addw
; SHIFT-NOT: mulw
; MUL: mulw
; CHECK: retw
  %product = mul i16 %x, 65527
  ret i16 %product
}

define i16 @thirtythree(i16 %x) {
; CHECK-LABEL: thirtythree:
; SHIFT-NOT: mulw
; SHIFT: movb $5, %cl
; SHIFT: shlw %cl,
; SHIFT: addw
; SHIFT-NOT: mulw
; MUL: mulw
; CHECK: retw
  %product = mul i16 %x, 33
  ret i16 %product
}

define i16 @thirteen(i16 %x) {
; CHECK-LABEL: thirteen:
; CHECK: mulw
; CHECK: retw
  %product = mul i16 %x, 13
  ret i16 %product
}

define i16 @variable(i16 %x, i16 %y) {
; CHECK-LABEL: variable:
; CHECK: mulw
; CHECK: retw
  %product = mul i16 %x, %y
  ret i16 %product
}

define i16 @power_of_two(i16 %x) {
; CHECK-LABEL: power_of_two:
; CHECK-NOT: mulw
; CHECK: shlw
; CHECK-NOT: mulw
; CHECK: retw
  %product = mul i16 %x, 8
  ret i16 %product
}

define i32 @full_product(i16 %x) {
; CHECK-LABEL: full_product:
; CHECK: mulw
; CHECK-NOT: mulw
; CHECK: retw
  %extended = zext i16 %x to i32
  %product = mul i32 %extended, 5
  ret i32 %product
}

define i16 @signed_defined_inputs(i16 %x) {
; CHECK-LABEL: signed_defined_inputs:
; SHIFT-NOT: mulw
; SHIFT: shlw
; SHIFT: addw
; SHIFT-NOT: mulw
; MUL: mulw
; CHECK: retw
  %product = mul nsw i16 %x, 5
  ret i16 %product
}

define i16 @frozen_product(i16 %x) {
; CHECK-LABEL: frozen_product:
; SHIFT-NOT: mulw
; SHIFT: shlw
; SHIFT: addw
; SHIFT-NOT: mulw
; MUL: mulw
; CHECK: retw
  %product = mul nuw i16 %x, 5
  %defined = freeze i16 %product
  ret i16 %defined
}

define i16 @single_volatile_input(ptr %p) {
; CHECK-LABEL: single_volatile_input:
; CHECK: movw ({{%[a-z]+}}),
; CHECK-NOT: movw ({{%[a-z]+}}),
; CHECK: retw
  %x = load volatile i16, ptr %p, align 2
  %product = mul i16 %x, 5
  ret i16 %product
}

define i16 @old_arch_new_tuning(i16 %x) "target-cpu"="i8086" "tune-cpu"="i80286" {
; CHECK-LABEL: old_arch_new_tuning:
; CHECK: mulw
; CHECK: retw
  %product = mul i16 %x, 5
  ret i16 %product
}

define i16 @new_arch_old_tuning(i16 %x) "target-cpu"="i80186" "tune-cpu"="i8088" {
; CHECK-LABEL: new_arch_old_tuning:
; CHECK: mulw
; CHECK: retw
  %product = mul i16 %x, 5
  ret i16 %product
}

define i16 @unoptimized(i16 %x) noinline optnone {
; CHECK-LABEL: unoptimized:
; CHECK: mulw
; CHECK: retw
  %product = mul i16 %x, 5
  ret i16 %product
}

define i16 @separate_low_and_high(i16 %x, ptr %output) {
; CHECK-LABEL: separate_low_and_high:
; CHECK: mulw
; CHECK-NOT: mulw
; CHECK-NOT: shlw
; CHECK: retw
  %extended = zext i16 %x to i32
  %product = mul i32 %extended, 5
  %upper = lshr i32 %product, 16
  %high = trunc i32 %upper to i16
  store volatile i16 %high, ptr %output
  %low = mul i16 %x, 5
  ret i16 %low
}

define i8 @promoted_byte(i8 %x) {
; CHECK-LABEL: promoted_byte:
; CHECK: retw
  %product = mul i8 %x, 5
  ret i8 %product
}

define i16 @undef_with_known_bits(i1 %valid, i16 %x) {
; CHECK-LABEL: undef_with_known_bits:
; CHECK: retw
  %value = select i1 %valid, i16 %x, i16 undef
  %bounded = and i16 %value, 3
  %product = mul i16 %bounded, 5
  %defined = freeze i16 %product
  ret i16 %defined
}

define i16 @word_floor_byte_bus_tuning(i16 %x) "target-cpu"="i8086" "tune-cpu"="i8088" {
; CHECK-LABEL: word_floor_byte_bus_tuning:
; TUNED-NOT: mulw
; TUNED: shlw %{{[a-z]+}}
; TUNED: shlw %{{[a-z]+}}
; TUNED: addw
; TUNED-NOT: mulw
; NOOPT: mulw
; CHECK: retw
  %product = mul i16 %x, 5
  ret i16 %product
}

define i1 @compare_product(i16 %x, i16 %limit) {
; CHECK-LABEL: compare_product:
; SHIFT: shlw
; SHIFT: addw
; MUL: mulw
; CHECK: cmpw
; CHECK: retw
  %product = mul i16 %x, 5
  %in_range = icmp slt i16 %product, %limit
  ret i1 %in_range
}
