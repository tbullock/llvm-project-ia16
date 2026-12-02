// REQUIRES: ia16-registered-target
// RUN: %clang --target=ia16 -ffreestanding -### -c %s 2>&1 | FileCheck %s --check-prefix=SOFT
// RUN: %clang --target=ia16 -ffreestanding -mia16-fp=soft -### -c %s 2>&1 | FileCheck %s --check-prefix=SOFT
// RUN: %clang --target=ia16 -ffreestanding -mia16-fp=auto -### -c %s 2>&1 | FileCheck %s --check-prefix=AUTO
// RUN: %clang --target=ia16 -ffreestanding -mia16-fp=required -### -c %s 2>&1 | FileCheck %s --check-prefix=REQUIRED
// RUN: %clang --target=ia16 -ffreestanding -mia16-fp=required -mia16-fp=soft -### -c %s 2>&1 | FileCheck %s --check-prefix=SOFT
// RUN: %clang --target=ia16 -march=i286 -mtune=i8088 -ffreestanding -mia16-fp=auto -msoft-float -### -c %s 2>&1 | FileCheck %s --check-prefix=AUTO
// RUN: not %clang --target=ia16 -mia16-fp=invalid -### -c %s 2>&1 | FileCheck %s --check-prefix=INVALID
// RUN: not %clang --target=i386 -mia16-fp=soft -### -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang --target=i386 -m16 -mia16-fp=auto -### -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang --target=x86_64 -mia16-fp=required -### -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// SOFT: "-mia16-fp=soft"
// AUTO: "-mia16-fp=auto"
// REQUIRED: "-mia16-fp=required"
// INVALID: error: invalid value 'invalid' in '-mia16-fp=invalid'
// TARGET: error: unsupported option '-mia16-fp={{.*}}' for target
float f(float x, float y) { return x + y; }

// RUN: mkdir -p %t.root/include/ia16 %t.root/lib/small
// RUN: cp %S/../../../ia16-runtime/include/ia16/identity.h %t.root/include/ia16/
// RUN: cp %S/../../../lld/ELF/IA16/ia16-small.ld %t.root/lib/small/
// RUN: touch %t.root/lib/small/crt0.o %t.root/lib/small/libc.a %t.root/lib/small/libclang_rt.builtins-ia16.a
// RUN: %clang --target=ia16-pc-dos-elf --sysroot=%t.root -mia16-fp=auto -### %s -o %t.auto.exe 2>&1 | FileCheck %s --check-prefix=AUTO-LINK
// RUN: %clang --target=ia16-pc-dos-elf --sysroot=%t.root -mia16-fp=required -### %s -o %t.required.exe 2>&1 | FileCheck %s --check-prefix=REQUIRED-LINK
// AUTO-LINK: "--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=auto;model=small"
// REQUIRED-LINK: "--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=required;model=small"
