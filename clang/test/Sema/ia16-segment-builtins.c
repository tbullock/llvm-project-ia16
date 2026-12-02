// RUN: %clang_cc1 -triple ia16-unknown-none-elf -fsyntax-only -verify %s
#if !__has_builtin(__builtin_ia16_FP_OFF) || !__has_builtin(__builtin_ia16_make_far)
#error missing target builtins
#endif
void __far *fp;
void __near *np;
void check(void) {
  signed char segment = -1;
  unsigned char offset = 1;
  fp = __builtin_ia16_make_far(0xffff, 0xffff);
  np = __builtin_ia16_make_near(0xffff);
  fp = __builtin_ia16_make_far(segment, offset);
  np = __builtin_ia16_make_near(offset);
  (void)__builtin_ia16_FP_OFF(fp);
  (void)__builtin_ia16_FP_SEG(np);
  (void)__builtin_ia16_FP_OFF(); // expected-error {{too few arguments}}
  (void)__builtin_ia16_FP_SEG(fp, fp); // expected-error {{too many arguments}}
  (void)__builtin_ia16_FP_OFF(1); // expected-error {{incompatible type}}
  (void)__builtin_ia16_FP_SEG((void __attribute__((address_space(6))) *)0); // expected-error {{incompatible type}}
  (void)__builtin_ia16_make_far(1, fp); // expected-error {{incompatible pointer to integer conversion}}
}
