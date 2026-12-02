// REQUIRES: ia16-registered-target, lld
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -O1 -mcmodel=tiny -ffreestanding -nostdlib \
// RUN:   %s -o %t.com
// RUN: %python -c "import pathlib; print(pathlib.Path(r'%t.com').read_bytes().hex())" \
// RUN:   | FileCheck %s --check-prefix=COMHEX
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -O1 -mcmodel=small -ffreestanding -nostdlib \
// RUN:   %s -o %t.exe
// RUN: %python -c "import pathlib; print(pathlib.Path(r'%t.exe').read_bytes().hex())" \
// RUN:   | FileCheck %s --check-prefix=MZHEX

// COMHEX: 5589e55dc3
// Small retains the initialized near-null byte and a paragraph before code.
// MZHEX: 4d5a3500010000000200fe0fffff0000feff0000000001001c00000000000000000000000000000000000000000000005589e55dc3

// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=tiny -ffreestanding -nostdlib -### %s -o %t.com 2>&1 \
// RUN:   | FileCheck %s --check-prefix=DRIVER-TINY
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=small -ffreestanding -nostdlib -### %s -o %t.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=DRIVER-SMALL
// DRIVER-TINY: {{.*}}ld.lld" {{.*}} "-T" "{{.*}}ia16-tiny.ld"
// DRIVER-TINY: {{.*}}llvm-ia16-mz" "--format=com"
// DRIVER-SMALL: {{.*}}ld.lld" {{.*}} "-T" "{{.*}}ia16-small.ld"
// DRIVER-SMALL: {{.*}}llvm-ia16-mz" "--format=mz"
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=small -ffreestanding -nostdlib -Wl,-Ttext=0x100 -### %s -o %t.address.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=SECTION-ADDRESS
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=small -ffreestanding -nostdlib -Wl,-Ttext-segment=0x1000 -### %s -o %t.segment.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=SECTION-SEGMENT
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=small -ffreestanding -nostdlib -Wl,-Ttext-segment,0x1000 -### %s -o %t.segment.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=SECTION-SEGMENT
// SECTION-SEGMENT: "-T" "{{.*}}ia16-small.ld"
// SECTION-SEGMENT: "-Ttext-segment{{(=0x1000|" "0x1000)}}"
// SECTION-ADDRESS: "-T" "{{.*}}ia16-small.ld"
// SECTION-ADDRESS: "-Ttext=0x100"
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=medium -ffreestanding -nostdlib -### %s -o %t.medium.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=DRIVER-MEDIUM
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=compact -ffreestanding -nostdlib -### %s -o %t.compact.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=DRIVER-COMPACT
// RUN: %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=large -ffreestanding -nostdlib -### %s -o %t.large.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=DRIVER-LARGE
// DRIVER-MEDIUM: {{.*}}ld.lld" {{.*}} "-T" "{{.*}}ia16-medium.ld"
// DRIVER-MEDIUM: {{.*}}llvm-ia16-mz" "--format=mz"
// DRIVER-COMPACT: {{.*}}ld.lld" {{.*}} "-T" "{{.*}}ia16-compact.ld"
// DRIVER-COMPACT: {{.*}}llvm-ia16-mz" "--format=mz"
// DRIVER-LARGE: {{.*}}ld.lld" {{.*}} "-T" "{{.*}}ia16-large.ld"
// DRIVER-LARGE: {{.*}}llvm-ia16-mz" "--format=mz"

// RUN: mkdir -p %t.root/lib/ldscripts
// RUN: cp %S/../../../lld/ELF/IA16/ia16-tiny.ld %t.root/lib/ldscripts/
// RUN: cp %S/../../../lld/ELF/IA16/ia16-small.ld %t.root/lib/ldscripts/
// RUN: mkdir -p %t.root/include/ia16 %t.root/lib/tiny %t.root/lib/small
// RUN: cp %S/../../../ia16-runtime/include/ia16/identity.h %t.root/include/ia16/
// RUN: touch %t.root/lib/tiny/crt0.o %t.root/lib/small/crt0.o
// RUN: touch %t.root/lib/tiny/libc.a %t.root/lib/tiny/libclang_rt.builtins-ia16.a
// RUN: touch %t.root/lib/small/libc.a %t.root/lib/small/libclang_rt.builtins-ia16.a
// RUN: %clang --target=ia16-pc-dos-elf --sysroot=%t.root -mcmodel=tiny \
// RUN:   -### %s -o %t.hosted.com 2>&1 | FileCheck %s --check-prefix=HOSTED
// HOSTED: "-T" "{{.*}}lib/ldscripts/ia16-tiny.ld"
// HOSTED: "-L{{.*}}lib/tiny" "{{.*}}lib/tiny/crt0.o"
// HOSTED: "-lc" "-lclang_rt.builtins-ia16"
// RUN: %clang --target=ia16-pc-dos-elf --sysroot=%t.root -mcmodel=tiny \
// RUN:   -L %t.extra -### %s -o %t.user-lib.com 2>&1 \
// RUN:   | FileCheck %s --check-prefix=USER-LIB
// USER-LIB: "-L{{.*}}.extra"
// USER-LIB: "-L{{.*}}lib/tiny"
// RUN: %clang --target=ia16-pc-dos-elf --sysroot=%t.root -mcmodel=tiny \
// RUN:   -ffreestanding -nostdlib -### %s -o %t.bare.com 2>&1 \
// RUN:   | FileCheck %s --check-prefix=BARE
// BARE: "-T" "{{.*}}lib/ldscripts/ia16-tiny.ld"
// BARE-NOT: crt0.o
// BARE-NOT: "-lc"
// BARE-NOT: clang_rt.builtins
// BARE: {{.*}}llvm-ia16-mz" "--format=com"
// RUN: %clang --target=ia16-pc-dos-elf --sysroot=%t.root -mcmodel=small \
// RUN:   -nostartfiles -### %s -o %t.no-start.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=NO-START
// NO-START: "-T" "{{.*}}lib/ldscripts/ia16-small.ld"
// NO-START-NOT: crt0.o
// NO-START: "-lc" "-lclang_rt.builtins-ia16"
// RUN: %clang --target=ia16-pc-dos-elf --sysroot=%t.root -mcmodel=small \
// RUN:   -nodefaultlibs -### %s -o %t.no-libs.exe 2>&1 \
// RUN:   | FileCheck %s --check-prefix=NO-LIBS
// NO-LIBS: "{{.*}}lib/small/crt0.o"
// NO-LIBS-NOT: "-lc"
// NO-LIBS-NOT: clang_rt.builtins
// NO-LIBS: {{.*}}llvm-ia16-mz" "--format=mz"

// RUN: rm %t.root/lib/tiny/crt0.o
// RUN: not %clang --target=ia16-pc-dos-elf --sysroot=%t.root \
// RUN:   -mcmodel=tiny -### %s -o %t.no-crt.com 2>&1 \
// RUN:   | FileCheck %s --check-prefix=NO-CRT
// NO-CRT: error: no such file or directory: '{{.*}}lib/tiny/crt0.o'

// RUN: not %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=tiny -ffreestanding -nostdlib %s -Wl,--ia16-invalid-option -o %t.fail.com \
// RUN:   2>&1 | FileCheck %s --check-prefix=LINK-FAIL
// LINK-FAIL: ld.lld: error: unknown argument '--ia16-invalid-option'
// RUN: test ! -e %t.fail.com
// RUN: mkdir -p %t.packer-fail
// RUN: not %clang --target=ia16-pc-dos-elf -B %S/../../../lld/ELF/IA16/ \
// RUN:   -mcmodel=tiny -ffreestanding -nostdlib %s -o %t.packer-fail 2>&1 \
// RUN:   | FileCheck %s --check-prefix=PACK-FAIL
// PACK-FAIL: llvm-ia16-mz: error: cannot create output: Is a directory
// PACK-FAIL: clang: error: linker command failed with exit code 1

void _start(void) {}
