; REQUIRES: ia16-registered-target
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf < %s 2>&1 | FileCheck %s
; CHECK: unsupported IA-16 musttail transfer
; An exposed frame cannot be discarded even for a mandatory tail hint.
@observed = global ptr null
declare ptr @llvm.frameaddress.p0(i32 immarg)
declare i16 @one(i16)
define i16 @observed_frame(i16 %a) {
  %p = call ptr @llvm.frameaddress.p0(i32 0)
  store ptr %p, ptr @observed
  %r = musttail call i16 @one(i16 %a)
  ret i16 %r
}
