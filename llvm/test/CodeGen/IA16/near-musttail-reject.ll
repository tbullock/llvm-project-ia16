; REQUIRES: ia16-registered-target
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf < %s 2>&1 | FileCheck %s
; CHECK: unsupported IA-16 musttail transfer
declare i16 @f(ptr addrspace(3))
define i16 @g(ptr addrspace(3) %p) {
  %r = musttail call i16 @f(ptr addrspace(3) %p)
  ret i16 %r
}
