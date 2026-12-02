; REQUIRES: ia16-registered-target
; RUN: split-file %s %t
; RUN: llc -mcpu=i80286 -filetype=obj %t/valid.ll -o %t/valid.o
; RUN: llvm-readobj --notes %t/valid.o | FileCheck %s --check-prefix=NOTE \
; RUN:   --implicit-check-not="Name: .note.ia16." --implicit-check-not="Owner: IA16"
; RUN: llc -filetype=obj %t/ordinary.ll -o %t/ordinary.o
; RUN: llvm-readelf -S %t/ordinary.o | FileCheck %s --check-prefix=ORDINARY
; RUN: not --crash llc -filetype=obj %t/malformed.ll -o /dev/null 2>&1 | FileCheck %s --check-prefix=MALFORMED
; NOTE: Format: elf32-i386
; NOTE: Name: .note.ia16.abi
; NOTE: Notes [
; NOTE-NEXT: {
; NOTE-NEXT: Owner: IA16
; NOTE-NEXT: Data size: 0xD
; NOTE-NEXT: Type: NT_VERSION (version)
; NOTE-NEXT: Description data (
; NOTE-NEXT: 0000: 49413136 2D414249 3A302E35 00
; NOTE-NEXT: )
; NOTE-NEXT: }
; NOTE-NEXT: ]
; NOTE: Name: .note.ia16.mode
; NOTE: Notes [
; NOTE-NEXT: {
; NOTE-NEXT: Owner: IA16
; NOTE-NEXT: Data size: 0x14
; NOTE-NEXT: Type: NT_ARCH (architecture)
; NOTE-NEXT: Description data (
; NOTE-NEXT: 0000: 49413136 2D4D4F44 453A7072 6F746563
; NOTE-NEXT: 0010: 74656400
; NOTE-NEXT: )
; NOTE-NEXT: }
; NOTE-NEXT: ]
; NOTE: Name: .note.ia16.runtime
; NOTE: Notes [
; NOTE-NEXT: {
; NOTE-NEXT: Owner: IA16
; NOTE-NEXT: Data size: 0x44
; NOTE-NEXT: Type: Unknown (0x00000003)
; NOTE-NEXT: Description data (
; NOTE-NEXT: 0000: 49413136 2D52543A 504D5445 5354313B
; NOTE-NEXT: 0010: 70726F76 69646572 3D706D74 6573743B
; NOTE-NEXT: 0020: 6D616368 696E653D 70636174 3238363B
; NOTE-NEXT: 0030: 66703D73 6F66743B 6D6F6465 6C3D736D
; NOTE-NEXT: 0040: 616C6C00
; NOTE-NEXT: )
; NOTE-NEXT: }
; NOTE-NEXT: ]

; ORDINARY-NOT: .note.ia16.runtime
; MALFORMED: IA-16 runtime identity requires an Error string module flag

;--- valid.ll
source_filename = "runtime-identity"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-unknown-none-elf"
define i16 @identity() { ret i16 7 }
!llvm.module.flags = !{!0, !1, !2, !3, !4, !5}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-memory-model", !"small"}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
!4 = !{i32 1, !"ia16-fp-policy", !"soft"}
!5 = !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small"}

;--- ordinary.ll
target triple = "ia16-unknown-none-elf"
define i16 @identity() { ret i16 7 }

;--- malformed.ll
target triple = "ia16-unknown-none-elf"
define i16 @identity() { ret i16 7 }
!llvm.module.flags = !{!0}
!0 = !{i32 1, !"ia16-runtime-identity", i32 7}
