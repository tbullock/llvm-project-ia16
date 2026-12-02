// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=SHORT
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=SHORT
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -fno-short-enums -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=INT
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -fno-short-enums -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=INT
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -fshort-enums -fno-short-enums -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=INT
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -fno-short-enums -fshort-enums -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=SHORT
// RUN: %clang --target=i386-unknown-none-elf -m16 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=INT

// SHORT: "-cc1"
// SHORT-SAME: "-fshort-enums"
// INT-NOT: "-fshort-enums"
// INT: "-cc1"
// INT-NOT: "-fshort-enums"

// Check the actual frontend result of the driver default and overrides.
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -ffreestanding -fsyntax-only -Xclang -verify %S/../Sema/ia16-enum-width.c
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -ffreestanding -fsyntax-only -Xclang -verify %S/../Sema/ia16-enum-width.c
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -fshort-enums -fsyntax-only -Xclang -verify %S/../Sema/ia16-enum-width.c
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -fno-short-enums -DFORCE16 -fsyntax-only -Xclang -verify %S/../Sema/ia16-enum-width.c
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -fno-short-enums -DFORCE16 -fsyntax-only -Xclang -verify %S/../Sema/ia16-enum-width.c
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -fshort-enums -fno-short-enums -DFORCE16 -fsyntax-only -Xclang -verify %S/../Sema/ia16-enum-width.c
// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -fno-short-enums -fshort-enums -fsyntax-only -Xclang -verify %S/../Sema/ia16-enum-width.c
