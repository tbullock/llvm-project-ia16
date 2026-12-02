// RUN: %clang -target ia16-unknown-none-elf -mcmodel=huge -march=i286 -mprotected-mode -### %s 2>&1 | FileCheck %s --check-prefix=PM
// RUN: %clang -target ia16-unknown-none-elf -mcmodel=huge -march=i286 -mprotected-mode -mreal-mode -### %s 2>&1 | FileCheck %s --check-prefix=REAL
// PM: "-target-abi" "huge-pm"
// REAL: "-target-abi" "huge"
