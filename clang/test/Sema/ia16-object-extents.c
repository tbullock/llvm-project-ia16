// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -DHUGE -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i80286 -target-feature +protected-mode -mcmodel=small -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i80286 -target-feature +protected-mode -mcmodel=huge -DHUGE -fsyntax-only -verify %s

// Types, extern declarations and size queries do not allocate storage.
typedef char large_type[32770];
extern char __near external[65535];
_Static_assert(sizeof(large_type) == 32770UL, "nonallocating type query");
struct oversized { char first[16384]; char second[16383]; char last; };
struct padded { char first[32765]; short last; };
char __near ordinary_ok[32767];
char __near ordinary_bad[32768]; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
const char __near a[32770] = {[32769] = 42}; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
char __far far_bad[32768]; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
__huge char huge_ok[65536];
// Huge real and protected domains intentionally differ.
#ifndef __IA16_PROTECTED_MODE__
__huge char huge_bad[1048576]; // expected-error {{array is too large}}
#endif
#ifndef HUGE
struct oversized record_bad; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
struct padded padding_bad; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
#else
struct oversized huge_record;
#endif
__huge struct oversized huge_record_ok;
void automatic(void) {
  char last[32767];
  struct oversized stack_bad; // expected-error {{IA-16 stack object exceeds 32767 bytes}}
  static char __near inferred[] = {[32767] = 1}; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
}
