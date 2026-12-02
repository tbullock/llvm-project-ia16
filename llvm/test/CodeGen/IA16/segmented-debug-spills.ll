; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -verify-machineinstrs -filetype=obj %s -o %t.o
; RUN: llvm-dwarfdump --debug-info %t.o | FileCheck %s
; RUN: llc -mtriple=ia16 -verify-machineinstrs %s -o - | FileCheck %s --check-prefix=ASM
;
; A 2-byte spilled pointer describes a 12-byte object. The explicit load
; reads exactly the spill at BP-6, rather than CU-width bytes or BP+0.
; CHECK: DW_OP_breg3 EBX+0
; CHECK-NEXT: {{.*}}DW_OP_breg5 EBP-6, DW_OP_deref_size 0x2
; CHECK-NEXT: {{.*}}DW_OP_breg3 EBX+0)
; CHECK: DW_OP_breg5 EBP-6, DW_OP_deref_size 0x2, DW_OP_plus_uconst 0x2
; CHECK: DW_OP_breg5 EBP-6
; CHECK-NOT: DW_OP_deref
; CHECK: DW_AT_name ("spill_plain")
; ASM: movw %bx, -6(%bp)
; ASM: #APP
; ASM: #NO_APP
; ASM: movw -6(%bp), %bx

target triple = "ia16"
define void @spill(ptr %input) addrspace(4) !dbg !4 {
  %p = getelementptr i16, ptr %input, i16 1
    #dbg_value(ptr %p, !8, !DIExpression(DW_OP_deref), !9)
  call void asm sideeffect "", "~{ax},~{bx},~{cx},~{dx},~{si},~{di}"(), !dbg !9
  store volatile i16 1, ptr %p, !dbg !9
  ret void, !dbg !9
}
!llvm.dbg.cu = !{!0}
!llvm.module.flags = !{!2,!3}
!0 = distinct !DICompileUnit(language: DW_LANG_C11, file: !1, producer: "test", isOptimized: true, runtimeVersion: 0, emissionKind: FullDebug)
!1 = !DIFile(filename: "spill.c", directory: "/")
!2 = !{i32 2, !"Dwarf Version", i32 5}
!3 = !{i32 2, !"Debug Info Version", i32 3}
!4 = distinct !DISubprogram(name: "spill", scope: !1, file: !1, line: 1, type: !5, scopeLine: 1, spFlags: DISPFlagDefinition | DISPFlagOptimized, unit: !0, retainedNodes: !7)
!5 = !DISubroutineType(types: !6)
!6 = !{null}
!7 = !{!8}
!8 = !DILocalVariable(name: "object", scope: !4, file: !1, line: 2, type: !10)
!9 = !DILocation(line: 2, column: 1, scope: !4)
!10 = !DICompositeType(tag: DW_TAG_structure_type, name: "large", file: !1, line: 1, size: 96, elements: !11)
!11 = !{}

define void @spill_offset(ptr %input) addrspace(4) !dbg !20 {
  %p = getelementptr i16, ptr %input, i16 1
    #dbg_value(ptr %p, !21, !DIExpression(DW_OP_deref, DW_OP_plus_uconst, 2), !22)
  call void asm sideeffect "", "~{ax},~{bx},~{cx},~{dx},~{si},~{di}"(), !dbg !22
  store volatile i16 1, ptr %p, !dbg !22
  ret void, !dbg !22
}
!20 = distinct !DISubprogram(name: "spill_offset", scope: !1, file: !1, line: 1, type: !5, scopeLine: 1, spFlags: DISPFlagDefinition | DISPFlagOptimized, unit: !0, retainedNodes: !23)
!21 = !DILocalVariable(name: "spill_offset", scope: !20, file: !1, line: 2, type: !10)
!22 = !DILocation(line: 2, column: 1, scope: !20)
!23 = !{!21}
define void @spill_plain(ptr %input) addrspace(4) !dbg !30 {
  %p = getelementptr i16, ptr %input, i16 1
    #dbg_value(ptr %p, !31, !DIExpression(), !32)
  call void asm sideeffect "", "~{ax},~{bx},~{cx},~{dx},~{si},~{di}"(), !dbg !32
  store volatile i16 1, ptr %p, !dbg !32
  ret void, !dbg !32
}
!30 = distinct !DISubprogram(name: "spill_plain", scope: !1, file: !1, line: 1, type: !5, scopeLine: 1, spFlags: DISPFlagDefinition | DISPFlagOptimized, unit: !0, retainedNodes: !33)
!31 = !DILocalVariable(name: "spill_plain", scope: !30, file: !1, line: 2, type: !12)
!32 = !DILocation(line: 2, column: 1, scope: !30)
!33 = !{!31}
!12 = !DIDerivedType(tag: DW_TAG_pointer_type, baseType: !10, size: 16)
