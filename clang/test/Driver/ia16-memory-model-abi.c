// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=compact -S -### %s 2>&1 | FileCheck %s --check-prefix=COMPACT
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=large -S -### %s 2>&1 | FileCheck %s --check-prefix=LARGE
// RUN: %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=small -S -### %s 2>&1 | FileCheck %s --check-prefix=SMALL
// RUN: %clang --target=i386-unknown-linux-gnu -m16 -S -### %s 2>&1 | FileCheck %s --check-prefix=M16
// RUN: %clang --target=x86_64-unknown-linux-gnu -S -### %s 2>&1 | FileCheck %s --check-prefix=X64
// RUN: not %clang -ffreestanding --target=ia16-pc-dos-elf -mcmodel=default -S -### %s 2>&1 | FileCheck %s --check-prefix=BAD-DEFAULT
// BAD-DEFAULT: unsupported argument 'default' to option '-mcmodel='
// COMPACT: "-target-abi" "compact"
// LARGE: "-target-abi" "large"
// SMALL: "-target-abi" "small"
// M16: "-triple" "i386-unknown-linux-code16"
// M16-NOT: "-target-abi" "compact"
// M16-NOT: "-target-abi" "large"
// X64: "-triple" "x86_64-unknown-linux-gnu"
// X64-NOT: "-target-abi" "compact"
// X64-NOT: "-target-abi" "large"
int value;
