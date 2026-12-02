// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16 -ffreestanding -emit-llvm -o - %s | FileCheck %s --check-prefix=SOFT
// RUN: %clang_cc1 -triple ia16 -ffreestanding -mia16-fp=auto -emit-llvm -o - %s | FileCheck %s --check-prefix=AUTO
// RUN: %clang_cc1 -triple ia16 -ffreestanding -mia16-fp=required -emit-llvm -o - %s | FileCheck %s --check-prefix=REQUIRED
// RUN: %clang_cc1 -triple ia16 -E -dM %s | FileCheck %s --check-prefix=MACRO-SOFT
// RUN: %clang_cc1 -triple ia16 -mia16-fp=auto -E -dM %s | FileCheck %s --check-prefix=MACRO-AUTO
// RUN: %clang_cc1 -triple ia16 -mia16-fp=required -E -dM %s | FileCheck %s --check-prefix=MACRO-REQUIRED
// RUN: not %clang_cc1 -triple ia16 -mia16-fp=bad -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=INVALID
// RUN: not %clang_cc1 -triple i386 -mia16-fp=soft -emit-llvm -o - %s 2>&1 | FileCheck %s --check-prefix=TARGET
// SOFT-NOT: !"ia16-fp-policy"
// AUTO: !{i32 1, !"ia16-fp-policy", !"auto"}
// REQUIRED: !{i32 1, !"ia16-fp-policy", !"required"}
// MACRO-SOFT: #define __IA16_FP_POLICY__ 0
// MACRO-AUTO: #define __IA16_FP_POLICY__ 1
// MACRO-REQUIRED: #define __IA16_FP_POLICY__ 2
// INVALID: invalid IA-16 floating-point policy 'bad'
// TARGET: option '-mia16-fp=' requires an IA-16 target
float f(float a, float b) { return a + b; }
