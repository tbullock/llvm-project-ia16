// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i8086 -E -dM %s | FileCheck %s --check-prefix=I8086
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i8088 -E -dM %s | FileCheck %s --check-prefix=I8088
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i80186 -E -dM %s | FileCheck %s --check-prefix=I186
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i186 -E -dM %s | FileCheck %s --check-prefix=I186
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i80188 -E -dM %s | FileCheck %s --check-prefix=I188
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i80286 -E -dM %s | FileCheck %s --check-prefix=I286
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i286 -E -dM %s | FileCheck %s --check-prefix=I286
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i80286 -mtune=i8088 -E -dM %s | FileCheck %s --check-prefixes=ARCH286,TUNE8088
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i286 -mprotected-mode -E -dM %s | FileCheck %s --check-prefix=PROTECTED
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i286 -mprotected-mode -mreal-mode -E -dM %s | FileCheck %s --check-prefix=REAL

// I8086-DAG: #define _M_IX86 0
// I8086-DAG: #define __IA16_ARCH_I8086 1
// I8086-DAG: #define __IA16_TUNE_I8086 1

// I8088-DAG: #define _M_IX86 0
// I8088-DAG: #define __IA16_ARCH_I8088 1
// I8088-DAG: #define __IA16_TUNE_I8088 1

// I186-DAG: #define _M_IX86 100
// I186-DAG: #define __IA16_ARCH_I80186 1
// I186-DAG: #define __IA16_TUNE_I80186 1
// I186-DAG: #define __IA16_FEATURE_SHIFT_IMM 1

// I188-DAG: #define _M_IX86 100
// I188-DAG: #define __IA16_ARCH_I80188 1
// I188-DAG: #define __IA16_TUNE_I80188 1
// I188-DAG: #define __IA16_FEATURE_SHIFT_IMM 1

// I286-DAG: #define _M_IX86 200
// I286-DAG: #define __IA16_ARCH_I80286 1
// I286-DAG: #define __IA16_TUNE_I80286 1
// I286-DAG: #define __IA16_FEATURE_80286 1

// ARCH286: #define __IA16_ARCH_I80286 1
// TUNE8088: #define __IA16_TUNE_I8088 1

// PROTECTED: #define __IA16_PROTECTED_MODE__ 1
// PROTECTED-NOT: #define __IA16_REAL_MODE__ 1
// REAL: #define __IA16_REAL_MODE__ 1
// REAL-NOT: #define __IA16_PROTECTED_MODE__ 1
