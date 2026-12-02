// REQUIRES: ia16-registered-target
// RUN: split-file %s %t
// DEFINE: %{cc} = %clang --target=ia16-unknown-none-elf -ffreestanding -c -o %t/out.o
// DEFINE: %{protected} = %{cc} -march=i80286 -mprotected-mode -O2

// These invalid globals must be rejected before optimization can change them.
// RUN: not %{cc} -mcmodel=compact -O0 -fcommon %t/flag-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=compact -O2 -fcommon %t/flag-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=compact -Os -fcommon %t/flag-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=large -O0 -fcommon %t/flag-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=large -O2 -fcommon %t/flag-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=large -Os -fcommon %t/flag-common.c 2>&1 | FileCheck %s --check-prefix=COMMON

// RUN: not %{cc} -mcmodel=compact -O0 %t/attr-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=compact -O2 %t/attr-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=compact -Os %t/attr-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=large -O0 %t/attr-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=large -O2 %t/attr-common.c 2>&1 | FileCheck %s --check-prefix=COMMON
// RUN: not %{cc} -mcmodel=large -Os %t/attr-common.c 2>&1 | FileCheck %s --check-prefix=COMMON

// RUN: not %{cc} -mcmodel=compact -O0 %t/data.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=compact -O2 %t/data.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=compact -Os %t/data.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=large -O0 %t/data.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=large -O2 %t/data.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=large -Os %t/data.c 2>&1 | FileCheck %s --check-prefix=SECTION

// RUN: not %{cc} -mcmodel=compact -O0 %t/custom.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=compact -O2 %t/custom.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=compact -Os %t/custom.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=large -O0 %t/custom.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=large -O2 %t/custom.c 2>&1 | FileCheck %s --check-prefix=SECTION
// RUN: not %{cc} -mcmodel=large -Os %t/custom.c 2>&1 | FileCheck %s --check-prefix=SECTION

// RUN: not %{cc} -mcmodel=compact -O0 %t/near-bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: not %{cc} -mcmodel=compact -O2 %t/near-bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: not %{cc} -mcmodel=compact -Os %t/near-bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: not %{cc} -mcmodel=large -O0 %t/near-bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: not %{cc} -mcmodel=large -O2 %t/near-bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: not %{cc} -mcmodel=large -Os %t/near-bss.c 2>&1 | FileCheck %s --check-prefix=BSS

// RUN: not %{cc} -mcmodel=compact -O0 %t/stack.c 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not %{cc} -mcmodel=compact -O2 %t/stack.c 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not %{cc} -mcmodel=compact -Os %t/stack.c 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not %{cc} -mcmodel=large -O0 %t/stack.c 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not %{cc} -mcmodel=large -O2 %t/stack.c 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not %{cc} -mcmodel=large -Os %t/stack.c 2>&1 | FileCheck %s --check-prefix=STACK

// Ordinary COMMON declarations remain legal in every model.
// RUN: %{cc} -mcmodel=tiny -fcommon %t/ordinary.c
// RUN: %{cc} -mcmodel=small -fcommon %t/ordinary.c
// RUN: %{cc} -mcmodel=medium -fcommon %t/ordinary.c
// RUN: %{cc} -mcmodel=compact -fcommon %t/ordinary.c
// RUN: %{cc} -mcmodel=large -fcommon %t/ordinary.c
// RUN: %{cc} -mcmodel=huge -fcommon %t/ordinary.c
// RUN: %if x86-registered-target %{ %clang --target=i386-unknown-linux-gnu -c %t/x86.c -o %t/out.o %}
// RUN: %if x86-registered-target %{ %clang --target=x86_64-unknown-linux-gnu -c %t/x86.c -o %t/out.o %}

// The near BSS family represents zero-filled storage even for far declarations.
// RUN: %{cc} -mcmodel=tiny -DQUALIFIER=__near %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=tiny -DQUALIFIER=__near -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: %{cc} -mcmodel=tiny -DQUALIFIER=__far %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=tiny -DQUALIFIER=__far -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS

// RUN: %{cc} -mcmodel=small -DQUALIFIER=__near %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=small -DQUALIFIER=__near -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: %{cc} -mcmodel=small -DQUALIFIER=__far %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=small -DQUALIFIER=__far -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS

// RUN: %{cc} -mcmodel=medium -DQUALIFIER=__near %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=medium -DQUALIFIER=__near -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: %{cc} -mcmodel=medium -DQUALIFIER=__far %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=medium -DQUALIFIER=__far -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS

// RUN: %{cc} -mcmodel=compact -DQUALIFIER=__near %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=compact -DQUALIFIER=__near -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: %{cc} -mcmodel=compact -DQUALIFIER=__far %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=compact -DQUALIFIER=__far -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS

// RUN: %{cc} -mcmodel=large -DQUALIFIER=__near %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=large -DQUALIFIER=__near -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: %{cc} -mcmodel=large -DQUALIFIER=__far %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=large -DQUALIFIER=__far -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS

// RUN: %{cc} -mcmodel=huge -DQUALIFIER=__near %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=huge -DQUALIFIER=__near -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS
// RUN: %{cc} -mcmodel=huge -DQUALIFIER=__far %t/bss.c
// RUN: llvm-readobj --sections %t/out.o | FileCheck %s --check-prefix=NOBITS
// RUN: not %{cc} -mcmodel=huge -DQUALIFIER=__far -DINITIALIZED %t/bss.c 2>&1 | FileCheck %s --check-prefix=BSS

// A legacy protected-mode far pointer needs a static selector.
// RUN: not %{protected} -mcmodel=small -DSECTION='".neardata.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{protected} -mcmodel=small -DSECTION='".nearbss.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{protected} -mcmodel=small %t/protected.c 2>&1 | FileCheck %s --check-prefix=FAR-SECTION
// RUN: not %{protected} -mcmodel=medium -DSECTION='".neardata.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{protected} -mcmodel=medium -DSECTION='".nearbss.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{protected} -mcmodel=medium %t/protected.c 2>&1 | FileCheck %s --check-prefix=FAR-SECTION
// RUN: not %{protected} -mcmodel=compact -DSECTION='".neardata.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{protected} -mcmodel=compact -DSECTION='".nearbss.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{protected} -mcmodel=large -DSECTION='".neardata.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{protected} -mcmodel=large -DSECTION='".nearbss.same"' %t/protected.c 2>&1 | FileCheck %s --check-prefix=SELECTOR
// RUN: not %{cc} -mcmodel=compact -O2 %t/cross-alias.c 2>&1 | FileCheck %s --check-prefix=ALIAS

// COMMON: near COMMON storage
// SECTION: near storage requires
// BSS: .nearbss requires a zero
// STACK: static SS storage
// NOBITS: Name: .nearbss.control
// NOBITS-NEXT: Type: SHT_NOBITS
// SELECTOR: unsupported static selector construction
// FAR-SECTION: selector-bearing far section
// ALIAS: cross-address-space near aliases are unsupported

//--- flag-common.c
int __near x;

//--- attr-common.c
int __near x __attribute__((common));

//--- data.c
int __near x __attribute__((section(".data"))) = 1;

//--- custom.c
int __near x __attribute__((section(".custom"))) = 1;

//--- near-bss.c
int __near x __attribute__((section(".nearbss.test"))) = 1;

//--- stack.c
int __seg_ss x = 1;

//--- ordinary.c
int x;

//--- x86.c
int x __attribute__((section(".custom"))) = 1;
int y __attribute__((common));

//--- bss.c
#ifdef INITIALIZED
#define INIT = 7
#else
#define INIT
#endif
int QUALIFIER x __attribute__((section(".nearbss.control"))) INIT;

//--- protected.c
#ifdef SECTION
int __far x __attribute__((section(SECTION)));
#else
int __far x;
#endif

//--- cross-alias.c
int __far x __attribute__((section(".neardata.same"))) = 7;
extern int __near y __attribute__((alias("x")));
