; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -mcpu=i8086 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,OLD -D#P=0
; RUN: opt -mtriple=ia16 -mcpu=i8088 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,OLD -D#P=1
; RUN: opt -mtriple=ia16 -mcpu=i80186 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,NEW -D#P=0
; RUN: opt -mtriple=ia16 -mcpu=i80188 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,NEW -D#P=1
; RUN: opt -mtriple=ia16 -mcpu=i80286 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,NEW -D#P=0

; Instruction units for size, relative work for speed, never CPU cycles.
define void @arithmetic(i8 %a, i8 %b, i16 %c, i16 %d, i32 %e, i32 %f, i64 %g, i64 %h) {
; CHECK-LABEL: function 'arithmetic'
; CHECK: costs of 1 for: {{.*}}add i8
; CHECK: costs of 1 for: {{.*}}sub i16
; CHECK: costs of 2 for: {{.*}}add i32
; CHECK: costs of 4 for: {{.*}}sub i64
; CHECK: costs of 2 for: {{.*}}and i32
; CHECK: costs of RThru:8 CodeSize:5 Lat:8 SizeLat:8 for: {{.*}}mul i8
; CHECK: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: {{.*}}mul i16
; CHECK: costs of RThru:14 CodeSize:5 Lat:14 SizeLat:14 for: {{.*}}mul i32
; CHECK: costs of RThru:[[#41+mul(14,P)]] CodeSize:16 Lat:[[#41+mul(14,P)]] SizeLat:[[#41+mul(14,P)]] for: {{.*}}mul i64
; CHECK: costs of RThru:9 CodeSize:2 Lat:9 SizeLat:9 for: {{.*}}udiv i16
; OLD: costs of RThru:[[#18+mul(3,P)]] CodeSize:4 Lat:[[#18+mul(3,P)]] SizeLat:[[#18+mul(3,P)]] for: {{.*}}sdiv i16
; NEW: costs of RThru:9 CodeSize:2 Lat:9 SizeLat:9 for: {{.*}}sdiv i16
; CHECK: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: {{.*}}urem i32
; CHECK: costs of RThru:[[#41+mul(14,P)]] CodeSize:16 Lat:[[#41+mul(14,P)]] SizeLat:[[#41+mul(14,P)]] for: {{.*}}srem i64
  %a8 = add i8 %a, %b
  %s16 = sub i16 %c, %d
  %a32 = add i32 %e, %f
  %s64 = sub i64 %g, %h
  %and32 = and i32 %e, %f
  %m8 = mul i8 %a, %b
  %m16 = mul i16 %c, %d
  %m32 = mul i32 %e, %f
  %m64 = mul i64 %g, %h
  %u16 = udiv i16 %c, %d
  %d16 = sdiv i16 %c, %d
  %r32 = urem i32 %e, %f
  %r64 = srem i64 %g, %h
  ret void
}

define void @byte_division(i8 %a, i8 %b) {
; CHECK-LABEL: function 'byte_division'
; CHECK: costs of RThru:13 CodeSize:6 Lat:13 SizeLat:13 for: {{.*}}udiv i8
; CHECK: costs of RThru:13 CodeSize:6 Lat:13 SizeLat:13 for: {{.*}}urem i8
; OLD: costs of RThru:[[#28+mul(3,P)]] CodeSize:14 Lat:[[#28+mul(3,P)]] SizeLat:[[#28+mul(3,P)]] for: {{.*}}sdiv i8
; NEW: costs of RThru:19 CodeSize:12 Lat:19 SizeLat:19 for: {{.*}}sdiv i8
; OLD: costs of RThru:[[#28+mul(3,P)]] CodeSize:14 Lat:[[#28+mul(3,P)]] SizeLat:[[#28+mul(3,P)]] for: {{.*}}srem i8
; NEW: costs of RThru:19 CodeSize:12 Lat:19 SizeLat:19 for: {{.*}}srem i8
  %q = udiv i8 %a, %b
  %r = urem i8 %a, %b
  %sq = sdiv i8 %a, %b
  %sr = srem i8 %a, %b
  ret void
}

define void @shifts(i8 %b, i16 %a, i16 %count, i32 %w, i32 %wc, i64 %q, i64 %qc) {
; CHECK-LABEL: function 'shifts'
; CHECK: costs of 0 for: {{.*}}shl i16 %a, 0
; CHECK: costs of 1 for: {{.*}}shl i16 %a, 1
; OLD: costs of 3 for: {{.*}}shl i16 %a, 3
; NEW: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: {{.*}}shl i16 %a, 3
; OLD: costs of RThru:5 CodeSize:2 Lat:5 SizeLat:5 for: {{.*}}lshr i8 %b, 4
; NEW: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: {{.*}}lshr i8 %b, 4
; OLD: costs of RThru:16 CodeSize:2 Lat:16 SizeLat:16 for: {{.*}}ashr i16 %a, 15
; NEW: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: {{.*}}ashr i16 %a, 15
; CHECK: costs of RThru:5 CodeSize:2 Lat:5 SizeLat:5 for: {{.*}}shl i16 %a, %count
; OLD: costs of RThru:19 CodeSize:5 Lat:19 SizeLat:19 for: {{.*}}shl i32 %w, 1
; NEW: costs of RThru:5 CodeSize:4 Lat:5 SizeLat:5 for: {{.*}}shl i32 %w, 1
; CHECK: costs of 1 for: {{.*}}shl i32 %w, 16
; CHECK: costs of RThru:[[#20+mul(4,P)]] CodeSize:5 Lat:[[#20+mul(4,P)]] SizeLat:[[#20+mul(4,P)]] for: {{.*}}shl i32 %w, %wc
; CHECK: costs of RThru:64 CodeSize:48 Lat:64 SizeLat:64 for: {{.*}}lshr i64 %q, %qc
; CHECK: costs of 1 for: {{.*}}lshr i64 %q, 32
; OLD: costs of RThru:5 CodeSize:2 Lat:5 SizeLat:5 for: {{.*}}mul i16 %a, 16
; NEW: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: {{.*}}mul i16 %a, 16
; CHECK: costs of 1 for: {{.*}}udiv i16 %a, 2
; CHECK: costs of 1 for: {{.*}}urem i16 %a, 8
  %z = shl i16 %a, 0
  %one = shl i16 %a, 1
  %three = shl i16 %a, 3
  %four = lshr i8 %b, 4
  %fifteen = ashr i16 %a, 15
  %v = shl i16 %a, %count
  %wide = shl i32 %w, 1
  %word = shl i32 %w, 16
  %varwide = shl i32 %w, %wc
  %varquad = lshr i64 %q, %qc
  %words = lshr i64 %q, 32
  %power = mul i16 %a, 16
  %divide = udiv i16 %a, 2
  %remainder = urem i16 %a, 8
  ret void
}

define void @casts(i8 %b, i16 %a, i32 %w, i64 %q) {
; CHECK-LABEL: function 'casts'
; CHECK: costs of 2 for: {{.*}}zext i8 %b to i16
; CHECK: costs of 5 for: {{.*}}sext i8 %b to i16
; CHECK: costs of 1 for: {{.*}}zext i16 %a to i32
; OLD: costs of RThru:16 CodeSize:2 Lat:16 SizeLat:16 for: {{.*}}sext i16 %a to i32
; NEW: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: {{.*}}sext i16 %a to i32
; CHECK: costs of 1 for: {{.*}}zext i32 %w to i64
; CHECK: costs of 0 for: {{.*}}trunc i64 %q to i32
; CHECK: costs of 0 for: {{.*}}trunc i32 %w to i16
; CHECK: costs of 1 for: {{.*}}trunc i16 %a to i8
  %z = zext i8 %b to i16
  %s = sext i8 %b to i16
  %zw = zext i16 %a to i32
  %sw = sext i16 %a to i32
  %zq = zext i32 %w to i64
  %tq = trunc i64 %q to i32
  %tw = trunc i32 %w to i16
  %tb = trunc i16 %a to i8
  ret void
}

; Per-function architecture wins over contradictory tuning, including when
; alternated in one module (no stale default-subtarget or last-function state).
define i16 @old_tuned_new(i16 %a, i16 %b) #0 {
; CHECK-LABEL: function 'old_tuned_new'
; CHECK: costs of RThru:18 CodeSize:4 Lat:18 SizeLat:18 for: {{.*}}sdiv
  %v = sdiv i16 %a, %b
  ret i16 %v
}
define i16 @new_tuned_old(i16 %a, i16 %b) #1 {
; CHECK-LABEL: function 'new_tuned_old'
; CHECK: costs of RThru:9 CodeSize:2 Lat:9 SizeLat:9 for: {{.*}}sdiv
  %v = sdiv i16 %a, %b
  ret i16 %v
}
define i16 @old_again(i16 %a) #2 {
; CHECK-LABEL: function 'old_again'
; CHECK: costs of 3 for: {{.*}}shl
  %v = shl i16 %a, 3
  ret i16 %v
}
define i16 @new_again(i16 %a) #3 {
; CHECK-LABEL: function 'new_again'
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: {{.*}}shl
  %v = shl i16 %a, 3
  ret i16 %v
}
attributes #0 = { "target-cpu"="i8086" "tune-cpu"="i80286" }
attributes #1 = { "target-cpu"="i80186" "tune-cpu"="i8086" }
attributes #2 = { "target-cpu"="i8088" "tune-cpu"="i80286" }
attributes #3 = { "target-cpu"="i80286" "tune-cpu"="i8086" }
