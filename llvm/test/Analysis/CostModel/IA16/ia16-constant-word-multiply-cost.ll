; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -mcpu=i8088 -codegen-opt-level=2 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,XT
; RUN: opt -mtriple=ia16 -mcpu=i8086 -codegen-opt-level=2 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,MUL
; RUN: opt -mtriple=ia16 -mcpu=i80188 -codegen-opt-level=2 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,MUL
; RUN: opt -mtriple=ia16 -mcpu=i8088 -codegen-opt-level=0 -passes='print<cost-model>' -cost-kind=all -disable-output %s 2>&1 | FileCheck %s --check-prefixes=CHECK,MUL

define i16 @speed_function(i16 %x, i16 %y) {
; CHECK-LABEL: function 'speed_function'
; XT: costs of RThru:4 CodeSize:3 Lat:4 SizeLat:4 for: {{.*}}mul i16 %x, 5
; MUL: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: {{.*}}mul i16 %x, 5
; XT: costs of RThru:4 CodeSize:6 Lat:4 SizeLat:4 for: {{.*}}mul i16 %five, -9
; MUL: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: {{.*}}mul i16 %five, -9
; CHECK: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: {{.*}}mul i16 %negative, %y
  %five = mul i16 %x, 5
  %negative = mul i16 %five, -9
  %variable = mul i16 %negative, %y
  ret i16 %variable
}

define i16 @size_function(i16 %x) optsize {
; CHECK-LABEL: function 'size_function'
; CHECK: costs of RThru:4 CodeSize:1 Lat:4 SizeLat:4 for: {{.*}}mul i16 %x, 5
  %five = mul i16 %x, 5
  ret i16 %five
}
