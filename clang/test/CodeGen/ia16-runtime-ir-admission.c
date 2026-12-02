// REQUIRES: ia16-registered-target, x86-registered-target
// RUN: split-file %s %t
// RUN: %clang --target=ia16 -march=i286 -mprotected-mode -ffreestanding -O2 -flto=thin '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -c %t/main.c -o %t/tagged.bc
// RUN: %clang --target=ia16 -march=i286 -mprotected-mode -ffreestanding -O2 -flto=thin -c %t/extra.c -o %t/untagged.bc
// RUN: %clang --target=ia16 -march=i286 -mprotected-mode -ffreestanding -O2 -flto=thin '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -c %t/extra.c -o %t/extra.bc
// RUN: %clang --target=ia16 -march=i286 -mprotected-mode -mcmodel=medium -ffreestanding -O2 -flto=thin '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' -c %t/extra.c -o %t/medium.bc
// RUN: %clang --target=ia16 -march=i286 -mprotected-mode '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -c -x ir %t/tagged.bc -o %t/requested.o
// RUN: llvm-dis %t/tagged.bc -o %t/tagged.ll
// RUN: sed 's/^target triple = .*/target triple = "x86_64-unknown-linux-gnu"/' %t/tagged.ll > %t/foreign.ll
// RUN: not %clang --target=ia16 -march=i286 -mprotected-mode -c -x ir %t/foreign.ll -o %t/override.o 2>&1 | FileCheck %s --check-prefix=ORIGINAL
// RUN: not %clang --target=x86_64 -c -x ir %t/tagged.bc -o %t/foreign.o 2>&1 | FileCheck %s --check-prefix=FOREIGN
// RUN: not %clang --target=ia16 -march=i286 -mprotected-mode '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -c -x ir %t/untagged.bc -o %t/missing.o 2>&1 | FileCheck %s --check-prefix=REQUEST
// RUN: not %clang --target=ia16 -march=i286 -mprotected-mode '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -c -x ir %t/medium.bc -o %t/mismatch.o 2>&1 | FileCheck %s --check-prefix=REQUEST
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -x ir %t/tagged.bc -mlink-bitcode-file %t/untagged.bc -emit-llvm -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUTS
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -x ir %t/untagged.bc -mlink-bitcode-file %t/tagged.bc -emit-llvm -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUTS
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -x ir %t/tagged.bc -mlink-builtin-bitcode %t/untagged.bc -emit-llvm -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUTS
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -x ir %t/tagged.bc -mlink-bitcode-file %t/untagged.bc -mlink-builtin-bitcode-postopt -emit-obj -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUTS
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -x ir %t/tagged.bc -mlink-bitcode-file %t/extra.bc -emit-obj -o %t/matched.o
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -x ir %t/tagged.bc -mlink-bitcode-file %t/extra.bc -emit-llvm -o - | FileCheck %s --check-prefix=LINKED
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -ffreestanding %t/main.c -mlink-bitcode-file %t/untagged.bc -emit-llvm -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUTS
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -ffreestanding %t/main.c -mlink-bitcode-file %t/extra.bc -emit-llvm -o /dev/null 2>&1 | FileCheck %s --check-prefix=INPUTS
// RUN: llvm-cat -b -o %t/mixed.bc %t/tagged.bc %t/untagged.bc
// RUN: not %clang --target=ia16 -march=i286 -mprotected-mode -c -x ir %t/mixed.bc -o %t/mixed.o 2>&1 | FileCheck %s --check-prefix=INPUTS
// RUN: %clang --target=x86_64 -S -emit-llvm -x ir %t/ordinary.ll -o - 2>&1 | FileCheck %s --check-prefix=ORDINARY
// ORDINARY: warning: overriding
// ORDINARY: target triple = "x86_64"
// ORDINARY-NOT: !"ia16-runtime-identity"
// LINKED-DAG: define {{.*}} @entry(
// LINKED-DAG: define {{.*}} @extra(
// ORIGINAL: IA-16 PMTEST runtime identity requires an IA16 input triple
// FOREIGN: tagged IA-16 input cannot be overridden to a foreign architecture
// REQUEST: explicit IA-16 runtime identity does not match the original IR module
// INPUTS: IA-16 runtime identity must match on every original bitcode module

//--- main.c
int entry(void) { return 7; }
//--- extra.c
int extra(void) { return 9; }

//--- ordinary.ll
target triple = "ia16-unknown-none-elf"
define i16 @ordinary() { ret i16 7 }
!llvm.module.flags = !{!0, !1, !2, !3}
!0 = !{i32 1, !"target-abi", !"small"}
!1 = !{i32 1, !"ia16-memory-model", !"small"}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
!3 = !{i32 1, !"ia16-protected-mode", i32 0}
