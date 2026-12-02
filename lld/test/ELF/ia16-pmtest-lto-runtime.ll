; REQUIRES: ia16, x86
; RUN: split-file %s %t
; RUN: llvm-as %t/good.ll -o %t/good.bc
; RUN: opt -module-summary %t/good.ll -o %t/good-thin.bc
; RUN: sed 's/@entry/@leaf/; /!4 =/d; s/, !4}/}/' %t/good.ll > %t/missing.ll
; RUN: llvm-as %t/missing.ll -o %t/missing.bc
; RUN: opt -module-summary %t/missing.ll -o %t/missing-thin.bc
; RUN: sed 's/@entry/@leaf/; s/small/medium/g; s/P4-/P5-/; s/addrspace(4)/addrspace(5)/' %t/good.ll > %t/medium.ll
; RUN: llvm-as %t/medium.ll -o %t/medium.bc
; RUN: opt -module-summary %t/medium.ll -o %t/medium-thin.bc
;
; Validate originals before compilation and both early-output paths. The
; original identity must survive repeated partial links, not just native output.
; RUN: ld.lld -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good.bc -o %t/full.o
; RUN: ld.lld -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good-thin.bc -o %t/thin.o
; RUN: llvm-readelf -S %t/full.o | FileCheck %s --check-prefix=NOTES
; RUN: llvm-readelf -S %t/thin.o | FileCheck %s --check-prefix=NOTES
; RUN: ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good.bc -o %t/partial.bc
; RUN: llvm-dis %t/partial.bc -o - | FileCheck %s --check-prefix=IDENTITY
; RUN: ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/partial.bc -o %t/again.bc
; RUN: ld.lld -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/again.bc -o %t/again.o
; RUN: ld.lld --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good-thin.bc -o %t/index
; RUN: not ld.lld -r --plugin-opt=emit-llvm %t/good.bc -o %t/unrequested 2>&1 | FileCheck %s --check-prefix=EXPLICIT
; RUN: not test -e %t/unrequested
; RUN: not ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=small' %t/good.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
; RUN: not ld.lld --thinlto-index-only %t/good-thin.bc -o %t/unrequested-index 2>&1 | FileCheck %s --check-prefix=EXPLICIT
; RUN: not ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good.bc %t/missing.bc -o %t/missing-output 2>&1 | FileCheck %s --check-prefix=MISSING
; RUN: not test -e %t/missing-output
; RUN: not ld.lld --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good-thin.bc %t/missing-thin.bc -o %t/missing-index 2>&1 | FileCheck %s --check-prefix=MISSING
; RUN: not ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good.bc %t/medium.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
;
; A container is one selected input, but admission covers each original module.
; RUN: sed 's/@entry/@leaf/' %t/good.ll | llvm-as -o %t/leaf.bc
; RUN: llvm-cat -b %t/good.bc %t/leaf.bc -o %t/all-tagged.bc
; RUN: ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/all-tagged.bc -o %t/merged.bc
; RUN: llvm-cat -b %t/good.bc %t/missing.bc -o %t/container.bc
; RUN: not ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/container.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
;
; Only extracted members impose runtime obligations or select an opt-in runtime.
; RUN: llvm-ar crs %t/missing.a %t/missing.bc
; RUN: llvm-ar crs %t/medium.a %t/medium.bc
; RUN: llvm-ar crs %t/tagged.a %t/leaf.bc
; RUN: ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good.bc %t/missing.a %t/medium.a -o %t/unused.bc
; RUN: not ld.lld -r --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good.bc -u leaf %t/missing.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
; RUN: not ld.lld --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/good-thin.bc -u leaf %t/medium.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
; RUN: ld.lld -r --plugin-opt=emit-llvm %t/missing.bc %t/tagged.a -o %t/unselected.bc
; RUN: not ld.lld -r --plugin-opt=emit-llvm -u leaf %t/tagged.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
; RUN: ld.lld -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/full.o -u leaf %t/tagged.a -o %t/mixed.o
;
; Fat-LTO follows the selected representation. Native and bitcode identities
; must not be confused, and native final checks remain in force after LTO.
; RUN: llvm-mc -triple=i386 -filetype=obj %t/plain.s -o %t/plain.o
; RUN: llvm-objcopy --add-section=.llvm.lto=%t/good-thin.bc --set-section-flags=.llvm.lto=exclude --set-section-type=.llvm.lto=0x6fff4c0c %t/plain.o %t/plain-fat.o
; RUN: ld.lld -r %t/plain-fat.o -o %t/native-selected.o
; RUN: not ld.lld --fat-lto-objects --plugin-opt=emit-llvm %t/plain-fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
; RUN: ld.lld --fat-lto-objects --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/plain-fat.o -o %t/bitcode-selected.bc
; RUN: llvm-objcopy --add-section=.llvm.lto=%t/medium-thin.bc --set-section-flags=.llvm.lto=exclude --set-section-type=.llvm.lto=0x6fff4c0c %t/full.o %t/tagged-fat.o
; RUN: ld.lld -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/tagged-fat.o -o %t/native-tagged.o
; RUN: not ld.lld --fat-lto-objects --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/tagged-fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
; RUN: not ld.lld -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/plain.o %t/good.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=NATIVE-MISSING
;
; Unrelated untagged IA16 and ordinary x86 bitcode retain their behavior.
; RUN: ld.lld -r %t/missing.bc -o %t/ordinary.o
; RUN: llvm-as %t/other.ll -o %t/other.bc
; RUN: opt -module-summary %t/other.ll -o %t/other-thin.bc
; RUN: ld.lld -r %t/other.bc -o %t/other.o
; RUN: ld.lld -r %t/other-thin.bc -o %t/other-thin.o
;
; EXPLICIT: IA-16 PMTEST runtime requires explicit matching --ia16-runtime
; MISSING: missing validated original-module IA-16 PMTEST runtime identity
; MISMATCH: is incompatible with expected IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small
; NATIVE-MISSING: missing IA-16 runtime identity
; NOTES-DAG: .note.ia16.abi
; NOTES-DAG: .note.ia16.mode
; NOTES-DAG: .note.ia16.runtime
; IDENTITY: !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small"}
;
;--- good.ll
target triple = "ia16-unknown-none-elf"
target datalayout = "e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
define i16 @entry() addrspace(4) #0 { ret i16 7 }
attributes #0 = { "target-cpu"="i80286" }
!llvm.module.flags = !{!0, !1, !2, !3, !5, !4}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-abi-version", i32 1280}
!2 = !{i32 1, !"ia16-protected-mode", i32 1}
!3 = !{i32 1, !"ia16-fp-policy", !"soft"}
!4 = !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small"}
!5 = !{i32 1, !"ia16-memory-model", !"small"}
;--- plain.s
.globl plain
plain:
  ret
;--- other.ll
target triple = "i386-unknown-linux-gnu"
target datalayout = "e-m:e-p:32:32-p270:32:32-p271:32:32-p272:64:64-i128:128-f64:32:64-f80:32-n8:16:32-S128"
define void @other() { ret void }
