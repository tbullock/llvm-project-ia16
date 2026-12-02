// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -emit-llvm -o - %s | FileCheck %s --check-prefix=SMALL
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -mcmodel=medium '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' -emit-llvm -o - %s | FileCheck %s --check-prefix=MEDIUM
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -mcmodel=large '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' -emit-llvm -o - %s | FileCheck %s --check-prefix=LARGE
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -mcmodel=compact '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' -emit-llvm -o - %s | FileCheck %s --check-prefix=COMPACT
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -mcmodel=huge '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' -emit-llvm -o - %s | FileCheck %s --check-prefix=HUGE
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -emit-llvm -o - %s | FileCheck %s --check-prefix=ABSENT
// RUN: %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -E -dM %s | FileCheck %s --check-prefix=MACRO
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=CONFIG
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -mcmodel=compact '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=CONFIG
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode -mia16-fp=auto '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=CONFIG
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -target-feature +protected-mode '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=INVALID
// RUN: not %clang_cc1 -triple ia16 -target-cpu i286 -mia16-runtime= -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=EMPTY
// RUN: not %clang_cc1 -triple x86_64 '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=TARGET
// SMALL-DAG: !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small"}
// SMALL-DAG: !{i32 1, !"ia16-fp-policy", !"soft"}
// SMALL-DAG: !{i32 1, !"ia16-memory-model", !"small"}
// SMALL-DAG: !{i32 1, !"ia16-protected-mode", i32 1}
// MEDIUM: !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium"}
// LARGE: !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large"}
// COMPACT: !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact"}
// HUGE-DAG: !{i32 1, !"ia16-runtime-identity", !"IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge"}
// HUGE-DAG: !{i32 1, !"ia16-abi-version", i32 1536}
// ABSENT-NOT: !"ia16-runtime-identity"
// ABSENT-NOT: !"ia16-fp-policy"
// MACRO: #define __IA16_RUNTIME_IDENTITY__ "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small"
// CONFIG: IA-16 runtime identity requires protected mode, matching memory model ABI and software FP
// INVALID: invalid IA-16 PMTEST software runtime identity
// EMPTY: invalid value '' in '-mia16-runtime='
// TARGET: option '-mia16-runtime=' requires an IA-16 target
int identity(void) { return 7; }
