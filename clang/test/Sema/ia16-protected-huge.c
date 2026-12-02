// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -target-cpu i80286 -target-feature +protected-mode -fsyntax-only -verify %s
char aligned __attribute__((aligned(32))); // expected-error {{requested alignment must be 16 bytes or smaller}}
void __far *bad(void) {
  return __builtin_ia16_make_far(0x48, 3); // expected-error {{protected huge AS1 selector must be divisible by 16}}
}
void __far *good(void) { return __builtin_ia16_make_far(0x40, 0x8000); }

// The provider data placement limit does not constrain code alignment.
void aligned_code(void) __attribute__((aligned(32)));

char __near near_limit[32767];
char __far far_limit[32767];
char __near near_too_large[32768]; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
char __far far_too_large[32768]; // expected-error {{IA-16 ordinary object exceeds 32767 bytes}}
char large_huge[131104];

// Preserve Clang's sufficiently-wide pointer/integer constant extension.
extern char external_huge[];
unsigned char low8 = (unsigned char)(unsigned long)(external_huge + 65537UL); // expected-error {{initializer element is not a compile-time constant}}
unsigned short low16 = (unsigned short)(unsigned long)(external_huge + 65537UL); // expected-error {{initializer element is not a compile-time constant}}
