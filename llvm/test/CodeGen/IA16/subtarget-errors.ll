; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: not --crash llc %t/cpu.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=CPU
; RUN: not --crash llc %t/tune.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=TUNE
; RUN: not --crash llc %t/mode.ll -mattr=+32bit-mode -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
; RUN: not --crash llc %t/mode.ll -mattr=+64bit-mode -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
; RUN: not --crash llc %t/mode.ll -mattr=-16bit-mode -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
; RUN: not --crash llc %t/conflict.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=CONFLICT
; RUN: not --crash llc %t/old-protected.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=PROTECTED
; CPU: invalid IA-16 CPU
; TUNE: invalid IA-16 tuning CPU
; MODE: IA-16 requires 16-bit execution mode
; CONFLICT: IA-16 function protected mode differs from module ABI
; PROTECTED: IA-16 protected mode requires an 80286 architecture CPU
;--- cpu.ll
target triple = "ia16-unknown-none-elf"
define void @f() "target-cpu"="i386" { ret void }
;--- tune.ll
target triple = "ia16-unknown-none-elf"
define void @f() "tune-cpu"="i386" { ret void }
;--- mode.ll
target triple = "ia16-unknown-none-elf"
define void @f() { ret void }
;--- conflict.ll
target triple = "ia16-unknown-none-elf"
define void @f() "target-cpu"="i80286" "target-features"="-protected-mode" { ret void }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
;--- old-protected.ll
target triple = "ia16-unknown-none-elf"
define void @f() "target-cpu"="i8086" "tune-cpu"="i80286" { ret void }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-protected-mode", i32 1}
