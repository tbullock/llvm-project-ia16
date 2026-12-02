// RUN: %clang_cc1 -triple ia16-pc-dos-elf -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -fsyntax-only -verify %s
int __near __far *conflict; // expected-error {{multiple address spaces specified for type}}
void bad(int __near *n, int __far *f, int __huge *h, int __seg_ss *s) {
  n = f; // expected-error {{changes address space of pointer}}
  f = h; // expected-error {{changes address space of pointer}}
  s = n; // expected-error {{changes address space of pointer}}
  int __far local; // expected-error {{automatic variable qualified with an address space}}
}
