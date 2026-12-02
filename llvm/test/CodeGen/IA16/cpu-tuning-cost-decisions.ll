; REQUIRES: ia16-registered-target
; RUN: opt -mtriple=ia16 -passes=speculative-execution -S %s | FileCheck %s --check-prefix=IR
; RUN: opt -mtriple=ia16 -passes=speculative-execution -S %s | llc -mtriple=ia16 -verify-machineinstrs | FileCheck %s --check-prefix=ASM
;
; The near call with one stack argument fits the usual speculation budget on
; 8086 tuning, while its word traffic exceeds that budget on 8088 tuning.
; These explicitly invoked pass decisions do not claim a default-pipeline win.
;
; IR-LABEL: define i16 @word_bus
; IR: entry:
; IR-NEXT: %v = call addrspace(4) i16 @pure(i16 %x)
; IR-NEXT: br i1
; ASM-LABEL: word_bus:
; ASM: callw pure
; ASM: je
; IR-LABEL: define i16 @byte_bus
; IR: entry:
; IR-NEXT: br i1
; IR: taken:
; IR-NEXT: %v = call addrspace(4) i16 @pure(i16 %x)
; ASM-LABEL: byte_bus:
; ASM: je
; ASM: callw pure

; IR-LABEL: define i16 @word_bus_186
; IR: entry:
; IR-NEXT: %v = call addrspace(4) i16 @pure(i16 %x)
; IR-NEXT: br i1
; ASM-LABEL: word_bus_186:
; ASM: callw pure
; ASM: je
; IR-LABEL: define i16 @byte_bus_188
; IR: entry:
; IR-NEXT: br i1
; IR: taken:
; IR-NEXT: %v = call addrspace(4) i16 @pure(i16 %x)
; ASM-LABEL: byte_bus_188:
; ASM: je
; ASM: callw pure

declare i16 @pure(i16) addrspace(4) nounwind speculatable willreturn memory(none)
define i16 @word_bus(i1 %c, i16 %x) #0 {
entry: br i1 %c, label %taken, label %exit
taken: %v = call addrspace(4) i16 @pure(i16 %x)
br label %exit
exit: %r = phi i16 [0, %entry], [%v, %taken]
ret i16 %r
}
define i16 @byte_bus(i1 %c, i16 %x) #1 {
entry: br i1 %c, label %taken, label %exit
taken: %v = call addrspace(4) i16 @pure(i16 %x)
br label %exit
exit: %r = phi i16 [0, %entry], [%v, %taken]
ret i16 %r
}
define i16 @word_bus_186(i1 %c, i16 %x) #2 {
entry: br i1 %c, label %taken, label %exit
taken: %v = call addrspace(4) i16 @pure(i16 %x)
br label %exit
exit: %r = phi i16 [0, %entry], [%v, %taken]
ret i16 %r
}
define i16 @byte_bus_188(i1 %c, i16 %x) #3 {
entry: br i1 %c, label %taken, label %exit
taken: %v = call addrspace(4) i16 @pure(i16 %x)
br label %exit
exit: %r = phi i16 [0, %entry], [%v, %taken]
ret i16 %r
}
attributes #0 = { "target-cpu"="i8086" "tune-cpu"="i8086" }
attributes #1 = { "target-cpu"="i8086" "tune-cpu"="i8088" }
attributes #2 = { "target-cpu"="i80186" "tune-cpu"="i80186" }
attributes #3 = { "target-cpu"="i80186" "tune-cpu"="i80188" }
