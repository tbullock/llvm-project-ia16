// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -E -dM -x c /dev/null | FileCheck %s --check-prefixes=NEAR,TINY
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -E -dM -x c /dev/null | FileCheck %s --check-prefixes=NEAR,SMALL
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -E -dM -x c /dev/null | FileCheck %s --check-prefixes=NEAR,MEDIUM
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -E -dM -x c /dev/null | FileCheck %s --check-prefixes=FAR,COMPACT
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -E -dM -x c /dev/null | FileCheck %s --check-prefixes=FAR,LARGE
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -E -dM -x c /dev/null | FileCheck %s --check-prefixes=HUGE

// NEAR-DAG: #define __SIZEOF_POINTER__ 2
// NEAR-DAG: #define __SIZE_TYPE__ long unsigned int
// NEAR-DAG: #define __PTRDIFF_TYPE__ int

// FAR-DAG: #define __SIZEOF_POINTER__ 4
// FAR-DAG: #define __SIZE_TYPE__ long unsigned int
// FAR-DAG: #define __PTRDIFF_TYPE__ int
// FAR-DAG: #define __INTPTR_TYPE__ long int
// FAR-DAG: #define __UINTPTR_TYPE__ long unsigned int

// HUGE-DAG: #define __SIZEOF_POINTER__ 4
// HUGE-DAG: #define __SIZE_TYPE__ long unsigned int
// HUGE-DAG: #define __PTRDIFF_TYPE__ long int
// HUGE-DAG: #define __IA16_CMODEL_HUGE__ 1
// HUGE-DAG: #define __HUGE__ 1

// TINY-DAG: #define __IA16_CMODEL_TINY__ 1
// TINY-DAG: #define __TINY__ 1
// SMALL-DAG: #define __IA16_CMODEL_SMALL__ 1
// SMALL-DAG: #define __SMALL__ 1
// MEDIUM-DAG: #define __IA16_CMODEL_MEDIUM__ 1
// MEDIUM-DAG: #define __MEDIUM__ 1
// COMPACT-DAG: #define __IA16_CMODEL_COMPACT__ 1
// COMPACT-DAG: #define __COMPACT__ 1
// LARGE-DAG: #define __IA16_CMODEL_LARGE__ 1
// LARGE-DAG: #define __LARGE__ 1
