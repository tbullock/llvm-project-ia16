; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -mcpu=i8086 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=NEAR,OLD -D#P=0
; RUN: opt -mtriple=ia16 -mcpu=i8088 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=NEAR,OLD -D#P=1
; RUN: opt -mtriple=ia16 -mcpu=i80186 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=NEAR,NEW -D#P=0
; RUN: opt -mtriple=ia16 -mcpu=i80188 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=NEAR,NEW -D#P=1
; RUN: opt -mtriple=ia16 -mcpu=i80286 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=NEAR,NEW -D#P=0
; RUN: opt -mtriple=ia16 -mcpu=i8086 -code-model=medium -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefix=FAR -D#P=0

define float @binary32(float %a, float %b) {
  %a1 = fadd float %a, %b
  %s = fsub float %a, %b
  %m = fmul float %a, %b
  %d = fdiv float %a, %b
  %n = fneg float %a
  ret float %a1
}
define double @binary64(double %a, double %b) {
  %a1 = fadd double %a, %b
  %s = fsub double %a, %b
  %m = fmul double %a, %b
  %d = fdiv double %a, %b
  %n = fneg double %a
  ret double %a1
}
define void @conversions(float %f, double %d, i8 %b, i16 %w, i32 %l, i64 %q) {
  %f2d = fpext float %f to double
  %d2f = fptrunc double %d to float
  %f2b = fptosi float %f to i8
  %f2w = fptoui float %f to i16
  %d2l = fptosi double %d to i32
  %d2q = fptoui double %d to i64
  %f2q = fptosi float %f to i64
  %sb2f = sitofp i8 %b to float
  %ub2f = uitofp i8 %b to float
  %sw2d = sitofp i16 %w to double
  %uw2d = uitofp i16 %w to double
  %sl2d = sitofp i32 %l to double
  %ul2f = uitofp i32 %l to float
  %sq2f = sitofp i64 %q to float
  %uq2d = uitofp i64 %q to double
  ret void
}

; NEAR-LABEL: function 'binary32'
; FAR-LABEL: function 'binary32'
; NEAR: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: %a1 =
; FAR: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %a1 =
; NEAR: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: %s =
; FAR: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %s =
; NEAR: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: %m =
; FAR: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %m =
; NEAR: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: %d =
; FAR: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %d =
; NEAR: costs of 2 for: %n =
; FAR: costs of 2 for: %n =
; NEAR-LABEL: function 'binary64'
; FAR-LABEL: function 'binary64'
; NEAR: costs of RThru:[[#41+mul(14,P)]] CodeSize:16 Lat:[[#41+mul(14,P)]] SizeLat:[[#41+mul(14,P)]] for: %a1 =
; FAR: costs of RThru:45 CodeSize:16 Lat:45 SizeLat:45 for: %a1 =
; NEAR: costs of RThru:[[#41+mul(14,P)]] CodeSize:16 Lat:[[#41+mul(14,P)]] SizeLat:[[#41+mul(14,P)]] for: %s =
; FAR: costs of RThru:45 CodeSize:16 Lat:45 SizeLat:45 for: %s =
; NEAR: costs of RThru:[[#41+mul(14,P)]] CodeSize:16 Lat:[[#41+mul(14,P)]] SizeLat:[[#41+mul(14,P)]] for: %m =
; FAR: costs of RThru:45 CodeSize:16 Lat:45 SizeLat:45 for: %m =
; NEAR: costs of RThru:[[#41+mul(14,P)]] CodeSize:16 Lat:[[#41+mul(14,P)]] SizeLat:[[#41+mul(14,P)]] for: %d =
; FAR: costs of RThru:45 CodeSize:16 Lat:45 SizeLat:45 for: %d =
; NEAR: costs of 2 for: %n =
; FAR: costs of 2 for: %n =
; NEAR-LABEL: function 'conversions'
; FAR-LABEL: function 'conversions'
; NEAR: costs of RThru:[[#29+mul(8,P)]] CodeSize:10 Lat:[[#29+mul(8,P)]] SizeLat:[[#29+mul(8,P)]] for: %f2d =
; FAR: costs of RThru:33 CodeSize:10 Lat:33 SizeLat:33 for: %f2d =
; NEAR: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: %d2f =
; FAR: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %d2f =
; NEAR: costs of RThru:[[#19+mul(3,P)]] CodeSize:5 Lat:[[#19+mul(3,P)]] SizeLat:[[#19+mul(3,P)]] for: %f2b =
; FAR: costs of RThru:23 CodeSize:5 Lat:23 SizeLat:23 for: %f2b =
; NEAR: costs of RThru:[[#18+mul(3,P)]] CodeSize:4 Lat:[[#18+mul(3,P)]] SizeLat:[[#18+mul(3,P)]] for: %f2w =
; FAR: costs of RThru:22 CodeSize:4 Lat:22 SizeLat:22 for: %f2w =
; NEAR: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: %d2l =
; FAR: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %d2l =
; NEAR: costs of RThru:[[#33+mul(10,P)]] CodeSize:12 Lat:[[#33+mul(10,P)]] SizeLat:[[#33+mul(10,P)]] for: %d2q =
; FAR: costs of RThru:37 CodeSize:12 Lat:37 SizeLat:37 for: %d2q =
; NEAR: costs of RThru:[[#29+mul(8,P)]] CodeSize:10 Lat:[[#29+mul(8,P)]] SizeLat:[[#29+mul(8,P)]] for: %f2q =
; FAR: costs of RThru:33 CodeSize:10 Lat:33 SizeLat:33 for: %f2q =
; OLD: costs of RThru:[[#40+mul(3,P)]] CodeSize:12 Lat:[[#40+mul(3,P)]] SizeLat:[[#40+mul(3,P)]] for: %sb2f =
; NEW: costs of RThru:[[#26+mul(3,P)]] CodeSize:11 Lat:[[#26+mul(3,P)]] SizeLat:[[#26+mul(3,P)]] for: %sb2f =
; FAR: costs of RThru:44 CodeSize:12 Lat:44 SizeLat:44 for: %sb2f =
; NEAR: costs of RThru:[[#21+mul(3,P)]] CodeSize:7 Lat:[[#21+mul(3,P)]] SizeLat:[[#21+mul(3,P)]] for: %ub2f =
; FAR: costs of RThru:25 CodeSize:7 Lat:25 SizeLat:25 for: %ub2f =
; OLD: costs of RThru:[[#46+mul(8,P)]] CodeSize:13 Lat:[[#46+mul(8,P)]] SizeLat:[[#46+mul(8,P)]] for: %sw2d =
; NEW: costs of RThru:[[#32+mul(8,P)]] CodeSize:12 Lat:[[#32+mul(8,P)]] SizeLat:[[#32+mul(8,P)]] for: %sw2d =
; FAR: costs of RThru:50 CodeSize:13 Lat:50 SizeLat:50 for: %sw2d =
; NEAR: costs of RThru:[[#30+mul(8,P)]] CodeSize:11 Lat:[[#30+mul(8,P)]] SizeLat:[[#30+mul(8,P)]] for: %uw2d =
; FAR: costs of RThru:34 CodeSize:11 Lat:34 SizeLat:34 for: %uw2d =
; NEAR: costs of RThru:[[#29+mul(8,P)]] CodeSize:10 Lat:[[#29+mul(8,P)]] SizeLat:[[#29+mul(8,P)]] for: %sl2d =
; FAR: costs of RThru:33 CodeSize:10 Lat:33 SizeLat:33 for: %sl2d =
; NEAR: costs of RThru:[[#18+mul(3,P)]] CodeSize:4 Lat:[[#18+mul(3,P)]] SizeLat:[[#18+mul(3,P)]] for: %ul2f =
; FAR: costs of RThru:22 CodeSize:4 Lat:22 SizeLat:22 for: %ul2f =
; NEAR: costs of RThru:[[#22+mul(5,P)]] CodeSize:6 Lat:[[#22+mul(5,P)]] SizeLat:[[#22+mul(5,P)]] for: %sq2f =
; FAR: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %sq2f =
; NEAR: costs of RThru:[[#33+mul(10,P)]] CodeSize:12 Lat:[[#33+mul(10,P)]] SizeLat:[[#33+mul(10,P)]] for: %uq2d =
; FAR: costs of RThru:37 CodeSize:12 Lat:37 SizeLat:37 for: %uq2d =
