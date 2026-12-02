// REQUIRES: ia16-registered-target
// RUN: split-file %s %t
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O0 -S -o /dev/null %t/arithmetic.c 2>&1 | FileCheck %s --check-prefix=ARITH
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O2 -S -o /dev/null %t/arithmetic.c 2>&1 | FileCheck %s --check-prefix=ARITH
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -Os -S -o /dev/null %t/arithmetic.c 2>&1 | FileCheck %s --check-prefix=ARITH
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O0 -S -o /dev/null %t/construction.c 2>&1 | FileCheck %s --check-prefix=CONSTRUCT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O2 -S -o /dev/null %t/construction.c 2>&1 | FileCheck %s --check-prefix=CONSTRUCT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -Os -S -o /dev/null %t/construction.c 2>&1 | FileCheck %s --check-prefix=CONSTRUCT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O0 -S -o /dev/null %t/global.c 2>&1 | FileCheck %s --check-prefix=GLOBAL
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O2 -S -o /dev/null %t/global.c 2>&1 | FileCheck %s --check-prefix=GLOBAL
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -Os -S -o /dev/null %t/global.c 2>&1 | FileCheck %s --check-prefix=GLOBAL
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O0 -S -o /dev/null %t/symbol.c 2>&1 | FileCheck %s --check-prefix=CONSTRUCT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O2 -S -o /dev/null %t/symbol.c 2>&1 | FileCheck %s --check-prefix=CONSTRUCT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -Os -S -o /dev/null %t/symbol.c 2>&1 | FileCheck %s --check-prefix=CONSTRUCT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O0 -S -o /dev/null %t/symbol-global.c 2>&1 | FileCheck %s --check-prefix=SYMBOL-GLOBAL
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O2 -S -o /dev/null %t/symbol-global.c 2>&1 | FileCheck %s --check-prefix=SYMBOL-GLOBAL
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -Os -S -o /dev/null %t/symbol-global.c 2>&1 | FileCheck %s --check-prefix=SYMBOL-GLOBAL
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O0 -S -o /dev/null %t/conversion.c 2>&1 | FileCheck %s --check-prefix=CONVERT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O2 -S -o /dev/null %t/conversion.c 2>&1 | FileCheck %s --check-prefix=CONVERT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -Os -S -o /dev/null %t/conversion.c 2>&1 | FileCheck %s --check-prefix=CONVERT
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O0 -S -o /dev/null %t/access.c 2>&1 | FileCheck %s --check-prefix=ACCESS
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -O2 -S -o /dev/null %t/access.c 2>&1 | FileCheck %s --check-prefix=ACCESS
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 -target-feature +protected-mode -Os -S -o /dev/null %t/access.c 2>&1 | FileCheck %s --check-prefix=ACCESS
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=small -target-cpu i80286 \
// RUN:   -target-feature +protected-mode -O2 -S -o /dev/null %t/null.c

// ARITH: IA-16 huge pointer arithmetic is unsupported in protected mode
// CONSTRUCT: IA-16 huge pointer construction is unsupported in protected mode
// GLOBAL: IA-16 huge pointer construction is unsupported in protected mode in global initializer 'global'
// SYMBOL-GLOBAL: IA-16 huge pointer construction is unsupported in protected mode in global initializer 'from_huge_global'
// CONVERT: IA-16 huge pointer conversion is unsupported in protected mode
// ACCESS: IA-16 huge memory access is unsupported in protected mode

//--- arithmetic.c
char __huge *invalid_arithmetic(void) {
  return (char __huge *)0x1234000ful + 17;
}

//--- construction.c
char __huge *invalid_construction(unsigned long value) {
  return (char __huge *)value;
}

//--- global.c
char __huge *global = (char __huge *)0x1234000ful;

//--- symbol.c
extern char __huge huge_data;
char __huge *invalid_symbol_construction(void) { return &huge_data; }

//--- symbol-global.c
char __huge huge_data;
char __huge *from_huge_global = &huge_data;

//--- conversion.c
char __huge *invalid_conversion(char __far *value) {
  return (char __huge *)value;
}

//--- access.c
char invalid_access(char __huge *value) { return *value; }

//--- null.c
char __huge *valid_null(void) { return (char __huge *)0; }
