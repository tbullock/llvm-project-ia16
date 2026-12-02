; REQUIRES: ia16-registered-target
; RUN: not --crash llc -mtriple=ia16-unknown-none-elf -o /dev/null %s 2>&1 \
; RUN:   | FileCheck %s

; Fast and C are the only IA-16 calling conventions.  Keep rejecting other
; conventions rather than silently assigning them the near stack ABI.

; CHECK: LLVM ERROR: unsupported IA-16 calling convention
define coldcc void @unsupported() {
  ret void
}
