// RUN: %clang -ffreestanding --target=ia16-unknown-none-elf -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefixes=ELF,DEFAULT
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefixes=DOS,DEFAULT

// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i8086 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU-I8086
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i8088 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU-I8088
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i80186 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU-I80186
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i186 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU-I186
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i80188 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU-I80188
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i80286 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU-I80286
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i286 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=CPU-I286

// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=i8086 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TUNE-I8086
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=i8088 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TUNE-I8088
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=i80186 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TUNE-I80186
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=i186 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TUNE-I186
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=i80188 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TUNE-I80188
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=i80286 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TUNE-I80286
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=i286 -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TUNE-I286

// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=tiny -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-TINY
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=small -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-SMALL
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=medium -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-MEDIUM
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=compact -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-COMPACT
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=large -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-LARGE
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=huge -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-HUGE
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=medium -mcmodel=compact -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-COMPACT
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=compact -mcmodel=large -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-LARGE
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=large -mcmodel=medium -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=MODEL-MEDIUM

// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i286 -mprotected-mode -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=PROTECTED
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i8086 -mreal-mode -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=REAL
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -march=i8086 -mprotected-mode -mreal-mode -### -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=REAL
// RUN: not %clang -ffreestanding --target=ia16-pc-dos-elf -march=i8086 -mreal-mode -mprotected-mode -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=BAD-PROTECTED

// RUN: not %clang -ffreestanding --target=ia16-pc-dos-elf -march=not-a-cpu -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=BAD-CPU
// RUN: not %clang -ffreestanding --target=ia16-pc-dos-elf -mtune=not-a-cpu -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=BAD-TUNE
// RUN: not %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=kernel -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=BAD-MODEL

// ELF: "-triple" "ia16-unknown-none-elf"
// DOS: "-triple" "ia16-pc-dos-elf"
// DEFAULT: "-target-cpu" "i8086"

// CPU-I8086: "-target-cpu" "i8086"
// CPU-I8088: "-target-cpu" "i8088"
// CPU-I80186: "-target-cpu" "i80186"
// CPU-I186: "-target-cpu" "i186"
// CPU-I80188: "-target-cpu" "i80188"
// CPU-I80286: "-target-cpu" "i80286"
// CPU-I286: "-target-cpu" "i286"

// TUNE-I8086: "-tune-cpu" "i8086"
// TUNE-I8088: "-tune-cpu" "i8088"
// TUNE-I80186: "-tune-cpu" "i80186"
// TUNE-I186: "-tune-cpu" "i186"
// TUNE-I80188: "-tune-cpu" "i80188"
// TUNE-I80286: "-tune-cpu" "i80286"
// TUNE-I286: "-tune-cpu" "i286"

// MODEL-TINY: "-mcmodel=tiny"
// MODEL-SMALL: "-mcmodel=small"
// MODEL-MEDIUM: "-mcmodel=medium"
// MODEL-COMPACT: "-mcmodel=compact"
// MODEL-LARGE: "-mcmodel=large"
// MODEL-HUGE: "-mcmodel=huge"

// PROTECTED: "-target-feature" "+protected-mode"
// REAL: "-target-feature" "-protected-mode"
// BAD-PROTECTED: error: invalid feature combination: IA-16 protected mode requires -march=i80286 or -march=i286
// BAD-CPU: error: unknown target CPU 'not-a-cpu'
// BAD-TUNE: error: unknown target CPU 'not-a-cpu'
// BAD-MODEL: error: unsupported argument 'kernel' to option '-mcmodel=' for target 'ia16-pc-dos-elf'

void use_matrix(void) {}
