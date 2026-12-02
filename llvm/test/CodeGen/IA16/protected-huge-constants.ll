; REQUIRES: ia16-registered-target
; RUN: llc -mcpu=i80286 -filetype=obj %s -o %t.o
; RUN: llvm-readobj --relocations %t.o | FileCheck %s --check-prefix=REL
; RUN: llvm-objdump -s --section=.hugedata %t.o | FileCheck %s --check-prefix=DATA
; REL-DAG: R_386_PLOW8
; REL-DAG: R_386_PLOW16
; REL-DAG: R_386_PHUGE32 near_array
; REL-DAG: R_386_PHUGE32 alias_array
; DATA: Contents of section .hugedata:
; DATA: 00817000 00010800
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P5-G2-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-n8:16-S16-A3"
@inner = addrspace(2) global ptr addrspace(1) getelementptr (i8, ptr addrspace(1) inttoptr (i32 7340288 to ptr addrspace(1)), i16 -32768), align 2
@outer = addrspace(2) global ptr addrspace(2) getelementptr (i8, ptr addrspace(2) addrspacecast (ptr addrspace(1) inttoptr (i32 7405312 to ptr addrspace(1)) to ptr addrspace(2)), i32 512), align 2
@arena = external addrspace(2) global [131104 x i8]
@lo8 = addrspace(2) global i8 ptrtoint (ptr addrspace(2) getelementptr ([131104 x i8], ptr addrspace(2) @arena, i32 0, i32 131071) to i8)
@lo16 = addrspace(2) global i16 ptrtoint (ptr addrspace(2) getelementptr ([131104 x i8], ptr addrspace(2) @arena, i32 0, i32 131071) to i16)
@near8 = addrspace(2) global i8 ptrtoint (ptr addrspace(2) addrspacecast (ptr inttoptr (i16 -512 to ptr) to ptr addrspace(2)) to i8)
@near16 = addrspace(2) global i16 ptrtoint (ptr addrspace(2) addrspacecast (ptr inttoptr (i16 -512 to ptr) to ptr addrspace(2)) to i16)
@near_array = external global [0 x i8]
@external_near = addrspace(2) global ptr addrspace(2) addrspacecast (ptr getelementptr ([0 x i8], ptr @near_array, i16 0, i16 -32767) to ptr addrspace(2))
@external_outer = addrspace(2) global ptr addrspace(2) getelementptr (i8, ptr addrspace(2) addrspacecast (ptr getelementptr ([0 x i8], ptr @near_array, i16 0, i16 -32767) to ptr addrspace(2)), i32 1)
@alias_array = global [100 x i8] zeroinitializer
@alias_mid = internal alias i8, getelementptr ([100 x i8], ptr @alias_array, i16 0, i16 50)
@alias_previous = addrspace(2) global ptr addrspace(2) addrspacecast (ptr getelementptr (i8, ptr @alias_mid, i16 -1) to ptr addrspace(2))
!llvm.module.flags = !{!0,!1,!2}
!0 = !{i32 1, !"target-abi", !"huge-pm"}
!1 = !{i32 1, !"ia16-abi-version", i32 1536}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
