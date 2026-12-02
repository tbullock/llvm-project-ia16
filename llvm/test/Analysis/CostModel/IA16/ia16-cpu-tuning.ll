; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s
; Tuning changes traffic estimates, while size and register work stay fixed.
; Interleave functions to catch stale subtarget/TTI selection.

declare void @near() addrspace(4)
declare void @far() addrspace(5)

define i16 @word_bus(ptr %p, ptr addrspace(1) %f, i16 %x) #0 {
; CHECK-LABEL: function 'word_bus'
; CHECK: costs of 1 for: %a = add i16
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %b = load i8
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %w = load i16
; CHECK: costs of RThru:7 CodeSize:4 Lat:7 SizeLat:7 for: %f8 = load i8
; CHECK: costs of RThru:7 CodeSize:4 Lat:7 SizeLat:7 for: %f16 = load i16
; CHECK: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: call addrspace(4)
; CHECK: costs of RThru:8 CodeSize:1 Lat:8 SizeLat:8 for: call addrspace(5)
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: ret i16
  %a = add i16 %x, 1
  %b = load i8, ptr %p, align 1
  %w = load i16, ptr %p, align 2
  %f8 = load i8, ptr addrspace(1) %f, align 1
  %f16 = load i16, ptr addrspace(1) %f, align 2
  call addrspace(4) void @near()
  call addrspace(5) void @far()
  ret i16 %a
}

define i16 @byte_bus(ptr %p, ptr addrspace(1) %f, i16 %x) #1 {
; CHECK-LABEL: function 'byte_bus'
; CHECK: costs of 1 for: %a = add i16
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %b = load i8
; CHECK: costs of RThru:3 CodeSize:1 Lat:3 SizeLat:3 for: %w = load i16
; CHECK: costs of RThru:9 CodeSize:4 Lat:9 SizeLat:9 for: %f8 = load i8
; CHECK: costs of RThru:10 CodeSize:4 Lat:10 SizeLat:10 for: %f16 = load i16
; CHECK: costs of RThru:5 CodeSize:1 Lat:5 SizeLat:5 for: call addrspace(4)
; CHECK: costs of RThru:10 CodeSize:1 Lat:10 SizeLat:10 for: call addrspace(5)
; CHECK: costs of RThru:3 CodeSize:1 Lat:3 SizeLat:3 for: ret i16
  %a = add i16 %x, 1
  %b = load i8, ptr %p, align 1
  %w = load i16, ptr %p, align 2
  %f8 = load i8, ptr addrspace(1) %f, align 1
  %f16 = load i16, ptr addrspace(1) %f, align 2
  call addrspace(4) void @near()
  call addrspace(5) void @far()
  ret i16 %a
}

define i16 @word_bus_again(ptr %p) #0 {
; CHECK-LABEL: function 'word_bus_again'
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %w = load i16
  %w = load i16, ptr %p, align 2
  ret i16 %w
}
define i16 @word_bus_186(ptr %p, ptr addrspace(1) %f, i16 %x) #2 {
; CHECK-LABEL: function 'word_bus_186'
; CHECK: costs of 1 for: %a = add i16
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %b = load i8
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %w = load i16
; CHECK: costs of RThru:7 CodeSize:4 Lat:7 SizeLat:7 for: %f8 = load i8
; CHECK: costs of RThru:7 CodeSize:4 Lat:7 SizeLat:7 for: %f16 = load i16
; CHECK: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: call addrspace(4)
; CHECK: costs of RThru:8 CodeSize:1 Lat:8 SizeLat:8 for: call addrspace(5)
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: ret i16
  %a = add i16 %x, 1
  %b = load i8, ptr %p, align 1
  %w = load i16, ptr %p, align 2
  %f8 = load i8, ptr addrspace(1) %f, align 1
  %f16 = load i16, ptr addrspace(1) %f, align 2
  call addrspace(4) void @near()
  call addrspace(5) void @far()
  ret i16 %a
}

define i16 @byte_bus_188(ptr %p, ptr addrspace(1) %f, i16 %x) #3 {
; CHECK-LABEL: function 'byte_bus_188'
; CHECK: costs of 1 for: %a = add i16
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: %b = load i8
; CHECK: costs of RThru:3 CodeSize:1 Lat:3 SizeLat:3 for: %w = load i16
; CHECK: costs of RThru:9 CodeSize:4 Lat:9 SizeLat:9 for: %f8 = load i8
; CHECK: costs of RThru:10 CodeSize:4 Lat:10 SizeLat:10 for: %f16 = load i16
; CHECK: costs of RThru:5 CodeSize:1 Lat:5 SizeLat:5 for: call addrspace(4)
; CHECK: costs of RThru:10 CodeSize:1 Lat:10 SizeLat:10 for: call addrspace(5)
; CHECK: costs of RThru:3 CodeSize:1 Lat:3 SizeLat:3 for: ret i16
  %a = add i16 %x, 1
  %b = load i8, ptr %p, align 1
  %w = load i16, ptr %p, align 2
  %f8 = load i8, ptr addrspace(1) %f, align 1
  %f16 = load i16, ptr addrspace(1) %f, align 2
  call addrspace(4) void @near()
  call addrspace(5) void @far()
  ret i16 %a
}

attributes #0 = { "target-cpu"="i8086" "tune-cpu"="i8086" }
attributes #1 = { "target-cpu"="i8086" "tune-cpu"="i8088" }
attributes #2 = { "target-cpu"="i80186" "tune-cpu"="i80186" }
attributes #3 = { "target-cpu"="i80186" "tune-cpu"="i80188" }
