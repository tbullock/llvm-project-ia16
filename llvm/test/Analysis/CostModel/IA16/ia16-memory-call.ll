; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -mcpu=i8086 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,OLD -D#P=0
; RUN: opt -mtriple=ia16 -mcpu=i8088 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,OLD -D#P=1
; RUN: opt -mtriple=ia16 -mcpu=i80186 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,NEW -D#P=0
; RUN: opt -mtriple=ia16 -mcpu=i80188 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,NEW -D#P=1
; RUN: opt -mtriple=ia16 -mcpu=i80286 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,NEW -D#P=0

@near_global = global i32 0
@far_global = addrspace(1) global i32 0

define void @memory(ptr %n, ptr addrspace(1) %f, ptr addrspace(2) %h, ptr addrspace(3) %s) {
  %n8 = load i8, ptr %n, align 1
  %n16 = load i16, ptr %n, align 2
  %n16odd = load i16, ptr %n, align 1
  %n32 = load i32, ptr %n, align 2
  %n64 = load i64, ptr %n, align 2
  %nptr = load ptr addrspace(1), ptr %n, align 2
  %fp = load double, ptr %n, align 2
  %f16 = load i16, ptr addrspace(1) %f, align 1
  %f32 = load i32, ptr addrspace(1) %f, align 2
  %h16 = load i16, ptr addrspace(2) %h, align 1
  %s16 = load i16, ptr addrspace(3) %s, align 2
  %sodd = load i16, ptr addrspace(3) %s, align 1
  %ng = load i32, ptr @near_global, align 2
  %fg = load i16, ptr addrspace(1) @far_global, align 2
  %fgwide = load i32, ptr addrspace(1) @far_global, align 2
  store i16 %n16, ptr %n, align 1
  store i32 %n32, ptr addrspace(1) %f, align 1
  store i16 %n16, ptr addrspace(3) %s, align 1
  ret void
}

declare i16 @near(i16) addrspace(4)
declare i16 @far(i16) addrspace(5)
declare x86_stdcallcc i16 @stdcall(i16) addrspace(4)
declare x86_stdcallcc i16 @variadic(i16, ...) addrspace(4)
declare x86_regcallcc i16 @registers(i16, i16, i16, i16) addrspace(4)
declare x86_regcallcc i16 @pair_after_word(i16, i32, i16) addrspace(4)
declare x86_regcallcc i16 @pair_inreg(i16, i32 inreg) addrspace(4)
declare void @bytes(i8 signext, i8 zeroext) addrspace(4)
declare void @payload(ptr byval([3 x i8])) addrspace(4)
declare i64 @wide() addrspace(4)
declare i32 @pair() addrspace(4)

define void @calls(ptr addrspace(4) %n, ptr addrspace(5) %f, ptr %p, i16 %x, i32 %w, i8 %b) {
  %a = call addrspace(4) i16 @near(i16 %x)
  %b1 = call addrspace(5) i16 @far(i16 %x)
  %c = call addrspace(4) i16 %n(i16 %x)
  %d = call addrspace(5) i16 %f(i16 %x)
  %e = call x86_stdcallcc addrspace(4) i16 @stdcall(i16 %x)
  %g = call x86_stdcallcc addrspace(4) i16 (i16, ...) @variadic(i16 %x, i32 %w)
  %r = call x86_regcallcc addrspace(4) i16 @registers(i16 %x, i16 %x, i16 %x, i16 %x)
  %r2 = call x86_regcallcc addrspace(4) i16 @pair_after_word(i16 %x, i32 %w, i16 %x)
  %r3 = call x86_regcallcc addrspace(4) i16 @pair_inreg(i16 %x, i32 inreg %w)
  call addrspace(4) void @bytes(i8 signext %b, i8 zeroext %b)
  call addrspace(4) void @payload(ptr byval([3 x i8]) %p)
  %q = call addrspace(4) i64 @wide()
  %q2 = call addrspace(4) i32 @pair()
  ret void
}

define void @protected_memory(ptr addrspace(1) %p, ptr addrspace(2) %h) #0 {
  %f = load i16, ptr addrspace(1) %p, align 1
  %v = load i16, ptr addrspace(2) %h, align 2
  %r = call addrspace(5) i16 @far(i16 0)
  ret void
}
attributes #0 = { "target-cpu"="i80286" "target-features"="+protected-mode" }

; CHECK-LABEL: memory
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %n8 = load i8, ptr %n, align 1
; CHECK: costs of RThru:[[#2+mul(1,P)]] CodeSize:1 Lat:[[#2+mul(1,P)]] SizeLat:[[#2+mul(1,P)]] for: %n16 = load i16, ptr %n, align 2
; OLD: costs of RThru:20 CodeSize:11 Lat:20 SizeLat:20 for: %n16odd = load i16, ptr %n, align 1
; NEW: costs of RThru:13 CodeSize:10 Lat:13 SizeLat:13 for: %n16odd = load i16, ptr %n, align 1
; CHECK: costs of RThru:[[#6+mul(2,P)]] CodeSize:4 Lat:[[#6+mul(2,P)]] SizeLat:[[#6+mul(2,P)]] for: %n32 = load i32, ptr %n, align 2
; CHECK: costs of RThru:[[#14+mul(4,P)]] CodeSize:10 Lat:[[#14+mul(4,P)]] SizeLat:[[#14+mul(4,P)]] for: %n64 = load i64, ptr %n, align 2
; CHECK: costs of RThru:[[#6+mul(2,P)]] CodeSize:4 Lat:[[#6+mul(2,P)]] SizeLat:[[#6+mul(2,P)]] for: %nptr = load ptr addrspace(1), ptr %n, align 2
; CHECK: costs of RThru:[[#14+mul(4,P)]] CodeSize:10 Lat:[[#14+mul(4,P)]] SizeLat:[[#14+mul(4,P)]] for: %fp = load double, ptr %n, align 2
; CHECK: costs of RThru:[[#7+mul(3,P)]] CodeSize:4 Lat:[[#7+mul(3,P)]] SizeLat:[[#7+mul(3,P)]] for: %f16 = load i16, ptr addrspace(1) %f, align 1
; CHECK: costs of RThru:[[#18+mul(6,P)]] CodeSize:12 Lat:[[#18+mul(6,P)]] SizeLat:[[#18+mul(6,P)]] for: %f32 = load i32, ptr addrspace(1) %f, align 2
; CHECK: costs of RThru:[[#7+mul(3,P)]] CodeSize:4 Lat:[[#7+mul(3,P)]] SizeLat:[[#7+mul(3,P)]] for: %h16 = load i16, ptr addrspace(2) %h, align 1
; CHECK: costs of RThru:[[#2+mul(1,P)]] CodeSize:1 Lat:[[#2+mul(1,P)]] SizeLat:[[#2+mul(1,P)]] for: %s16 = load i16, ptr addrspace(3) %s, align 2
; OLD: costs of RThru:20 CodeSize:11 Lat:20 SizeLat:20 for: %sodd = load i16, ptr addrspace(3) %s, align 1
; NEW: costs of RThru:13 CodeSize:10 Lat:13 SizeLat:13 for: %sodd = load i16, ptr addrspace(3) %s, align 1
; CHECK: costs of RThru:[[#4+mul(2,P)]] CodeSize:2 Lat:[[#4+mul(2,P)]] SizeLat:[[#4+mul(2,P)]] for: %ng = load i32, ptr @near_global, align 2
; CHECK: costs of RThru:[[#9+mul(3,P)]] CodeSize:6 Lat:[[#9+mul(3,P)]] SizeLat:[[#9+mul(3,P)]] for: %fg = load i16, ptr addrspace(1) @far_global, align 2
; CHECK: costs of RThru:[[#20+mul(6,P)]] CodeSize:14 Lat:[[#20+mul(6,P)]] SizeLat:[[#20+mul(6,P)]] for: %fgwide = load i32, ptr addrspace(1) @far_global, align 2
; OLD: costs of RThru:17 CodeSize:8 Lat:17 SizeLat:17 for: store i16 %n16, ptr %n, align 1
; NEW: costs of RThru:10 CodeSize:7 Lat:10 SizeLat:10 for: store i16 %n16, ptr %n, align 1
; CHECK: costs of RThru:[[#18+mul(6,P)]] CodeSize:12 Lat:[[#18+mul(6,P)]] SizeLat:[[#18+mul(6,P)]] for: store i32 %n32, ptr addrspace(1) %f, align 1
; OLD: costs of RThru:17 CodeSize:8 Lat:17 SizeLat:17 for: store i16 %n16, ptr addrspace(3) %s, align 1
; NEW: costs of RThru:10 CodeSize:7 Lat:10 SizeLat:10 for: store i16 %n16, ptr addrspace(3) %s, align 1
; CHECK: costs of RThru:[[#2+mul(1,P)]] CodeSize:1 Lat:[[#2+mul(1,P)]] SizeLat:[[#2+mul(1,P)]] for: ret void
; CHECK-LABEL: calls
; CHECK: costs of RThru:[[#7+mul(2,P)]] CodeSize:3 Lat:[[#7+mul(2,P)]] SizeLat:[[#7+mul(2,P)]] for: %a = call addrspace(4) i16 @near(i16 %x)
; CHECK: costs of RThru:[[#11+mul(3,P)]] CodeSize:3 Lat:[[#11+mul(3,P)]] SizeLat:[[#11+mul(3,P)]] for: %b1 = call addrspace(5) i16 @far(i16 %x)
; CHECK: costs of RThru:[[#8+mul(2,P)]] CodeSize:3 Lat:[[#8+mul(2,P)]] SizeLat:[[#8+mul(2,P)]] for: %c = call addrspace(4) i16 %n(i16 %x)
; CHECK: costs of RThru:[[#16+mul(7,P)]] CodeSize:5 Lat:[[#16+mul(7,P)]] SizeLat:[[#16+mul(7,P)]] for: %d = call addrspace(5) i16 %f(i16 %x)
; CHECK: costs of RThru:[[#6+mul(2,P)]] CodeSize:2 Lat:[[#6+mul(2,P)]] SizeLat:[[#6+mul(2,P)]] for: %e = call x86_stdcallcc addrspace(4) i16 @stdcall(i16 %x)
; CHECK: costs of RThru:[[#11+mul(4,P)]] CodeSize:5 Lat:[[#11+mul(4,P)]] SizeLat:[[#11+mul(4,P)]] for: %g = call x86_stdcallcc addrspace(4) i16 (i16, ...) @variadic(i16 %x, i32 %w)
; CHECK: costs of RThru:[[#9+mul(2,P)]] CodeSize:5 Lat:[[#9+mul(2,P)]] SizeLat:[[#9+mul(2,P)]] for: %r = call x86_regcallcc addrspace(4) i16 @registers(i16 %x, i16 %x, i16 %x, i16 %x)
; CHECK: costs of RThru:[[#11+mul(4,P)]] CodeSize:5 Lat:[[#11+mul(4,P)]] SizeLat:[[#11+mul(4,P)]] for: %r2 = call x86_regcallcc addrspace(4) i16 @pair_after_word(i16 %x, i32 %w, i16 %x)
; CHECK: costs of RThru:[[#7+mul(1,P)]] CodeSize:4 Lat:[[#7+mul(1,P)]] SizeLat:[[#7+mul(1,P)]] for: %r3 = call x86_regcallcc addrspace(4) i16 @pair_inreg(i16 %x, i32 inreg %w)
; CHECK: costs of RThru:[[#16+mul(3,P)]] CodeSize:11 Lat:[[#16+mul(3,P)]] SizeLat:[[#16+mul(3,P)]] for: call addrspace(4) void @bytes(i8 signext %b, i8 zeroext %b)
; CHECK: costs of RThru:[[#17+mul(4,P)]] CodeSize:10 Lat:[[#17+mul(4,P)]] SizeLat:[[#17+mul(4,P)]] for: call addrspace(4) void @payload(ptr byval([3 x i8]) %p)
; CHECK: costs of RThru:[[#16+mul(6,P)]] CodeSize:8 Lat:[[#16+mul(6,P)]] SizeLat:[[#16+mul(6,P)]] for: %q = call addrspace(4) i64 @wide()
; CHECK: costs of RThru:[[#4+mul(1,P)]] CodeSize:1 Lat:[[#4+mul(1,P)]] SizeLat:[[#4+mul(1,P)]] for: %q2 = call addrspace(4) i32 @pair()
; CHECK: costs of RThru:[[#2+mul(1,P)]] CodeSize:1 Lat:[[#2+mul(1,P)]] SizeLat:[[#2+mul(1,P)]] for: ret void
; CHECK-LABEL: protected_memory
; CHECK: costs of RThru:11 CodeSize:4 Lat:11 SizeLat:11 for: %f = load i16, ptr addrspace(1) %p, align 1
; CHECK: costs of Invalid for: %v = load i16, ptr addrspace(2) %h, align 2
; CHECK: costs of RThru:15 CodeSize:3 Lat:15 SizeLat:15 for: %r = call addrspace(5) i16 @far(i16 0)
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: ret void
