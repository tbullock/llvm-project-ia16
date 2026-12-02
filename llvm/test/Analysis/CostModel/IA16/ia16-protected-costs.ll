; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -mcpu=i80286 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s
; RUN: opt -mtriple=ia16 -mcpu=i80286 -code-model=medium -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefix=HELPER
; Mode selects descriptor work; tuning remains independent and size unchanged.

declare void @far() addrspace(5)

define i16 @real(ptr addrspace(1) %p) #0 {
; CHECK-LABEL: function 'real'
; CHECK: costs of RThru:7 CodeSize:4 Lat:7 SizeLat:7 for: %v = load i16
; CHECK: costs of RThru:8 CodeSize:1 Lat:8 SizeLat:8 for: call addrspace(5)
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: ret i16
  %v = load i16, ptr addrspace(1) %p, align 2
  call addrspace(5) void @far()
  ret i16 %v
}

define i16 @protected(ptr addrspace(1) %p) #1 {
; CHECK-LABEL: function 'protected'
; CHECK: costs of RThru:11 CodeSize:4 Lat:11 SizeLat:11 for: %v = load i16
; CHECK: costs of RThru:12 CodeSize:1 Lat:12 SizeLat:12 for: call addrspace(5)
; CHECK: costs of RThru:2 CodeSize:1 Lat:2 SizeLat:2 for: ret i16
  %v = load i16, ptr addrspace(1) %p, align 2
  call addrspace(5) void @far()
  ret i16 %v
}

define void @far_return() addrspace(5) #1 {
; CHECK-LABEL: function 'far_return'
; CHECK: costs of RThru:8 CodeSize:1 Lat:8 SizeLat:8 for: ret void
  ret void
}

define void @interrupt_return() #2 {
; CHECK-LABEL: function 'interrupt_return'
; CHECK: costs of RThru:16 CodeSize:1 Lat:16 SizeLat:16 for: ret void
  ret void
}

define void @protected_byte_tune(ptr addrspace(1) %p) #3 {
; CHECK-LABEL: function 'protected_byte_tune'
; CHECK: costs of RThru:14 CodeSize:4 Lat:14 SizeLat:14 for: %v = load i16
; CHECK: costs of RThru:14 CodeSize:1 Lat:14 SizeLat:14 for: call addrspace(5)
  %v = load i16, ptr addrspace(1) %p, align 2
  call addrspace(5) void @far()
  ret void
}

define void @real_again() addrspace(5) #0 {
; CHECK-LABEL: function 'real_again'
; CHECK: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: ret void
  ret void
}

attributes #0 = { "target-cpu"="i80286" "tune-cpu"="i286" "target-features"="-protected-mode" }
attributes #1 = { "target-cpu"="i80286" "tune-cpu"="i286" "target-features"="+protected-mode" }
attributes #2 = { "ia16-interrupt" "target-cpu"="i80286" "tune-cpu"="i80286" "target-features"="+protected-mode" }
attributes #3 = { "target-cpu"="i80286" "tune-cpu"="i80188" "target-features"="+protected-mode" }

; Medium-model helpers use far calls; preserve their separate body allowance.
define float @real_helper(float %a, float %b) #0 {
; HELPER-LABEL: function 'real_helper'
; HELPER: costs of RThru:26 CodeSize:6 Lat:26 SizeLat:26 for: %v = fadd float
  %v = fadd float %a, %b
  ret float %v
}
define float @protected_helper(float %a, float %b) #1 {
; HELPER-LABEL: function 'protected_helper'
; HELPER: costs of RThru:30 CodeSize:6 Lat:30 SizeLat:30 for: %v = fadd float
  %v = fadd float %a, %b
  ret float %v
}
