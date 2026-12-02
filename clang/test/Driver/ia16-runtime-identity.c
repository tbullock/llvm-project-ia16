// REQUIRES: ia16-registered-target
// RUN: %clang --target=ia16 -march=i286 -mprotected-mode -ffreestanding -mcmodel=compact '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' -### -c %s 2>&1 | FileCheck %s --check-prefix=FORWARD
// RUN: %clang --target=ia16 -march=i286 -mprotected-mode -ffreestanding -mcmodel=compact -mia16-runtime=bad '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' -### -c %s 2>&1 | FileCheck %s --check-prefix=FORWARD
// RUN: not %clang --target=x86_64 -ffreestanding '-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' -### -c %s 2>&1 | FileCheck %s --check-prefix=TARGET
// RUN: not %clang --target=ia16 -ffreestanding -mia16-runtime= -### -c %s 2>&1 | FileCheck %s --check-prefix=EMPTY
// FORWARD-NOT: "-mia16-runtime=bad"
// FORWARD: "-mia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact"
// TARGET: error: unsupported option '-mia16-runtime={{.*}}' for target
// EMPTY: error: invalid value '' in '-mia16-runtime='
int value;
