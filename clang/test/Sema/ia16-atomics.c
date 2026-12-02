// RUN: %clang_cc1 -triple ia16-unknown-none-elf -std=c11 -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c17 -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c23 -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c11 -mcmodel=tiny -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c11 -mcmodel=medium -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c11 -mcmodel=compact -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c11 -mcmodel=large -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c11 -mcmodel=huge -verify=ia16 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -std=c11 -target-cpu i286 -target-feature +protected-mode -verify=ia16 %s
// RUN: %clang_cc1 -triple i386-unknown-none-elf -std=c11 -verify=x86 %s
// x86-no-diagnostics

#if defined(__IA16__) && __STDC_NO_ATOMICS__ != 1
#error IA-16 must advertise the absence of C atomics.
#endif

_Atomic(int) atomic_specifier; // ia16-error {{atomic types are not supported in}}
_Atomic int atomic_qualifier; // ia16-error {{atomic types are not supported in}}
typedef _Atomic(unsigned long) atomic_typedef; // ia16-error {{atomic types are not supported in}}
struct S {
  _Atomic(int *) pointer; // ia16-error {{atomic types are not supported in}}
};

// Ordinary and volatile scalar declarations remain supported.
int ordinary;
volatile int volatile_value;
