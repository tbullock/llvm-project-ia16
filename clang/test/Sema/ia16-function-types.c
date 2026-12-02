// RUN: %clang_cc1 -triple ia16-unknown-none-elf -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=compact -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=tiny -fsyntax-only -verify %s
// expected-no-diagnostics

typedef int Near(void) __near;
typedef int Far(void) __far;
_Static_assert(sizeof(Near *) == 2, "near function pointer");
_Static_assert(sizeof(Far *) == 4, "far function pointer");
_Static_assert(_Alignof(Far *) == 2, "far pointer alignment");
#if defined(__MEDIUM__) || defined(__LARGE__) || defined(__HUGE__)
_Static_assert(sizeof(int (*)(void)) == 4, "default far code");
#else
_Static_assert(sizeof(int (*)(void)) == 2, "default near code");
#endif
struct Functions { Near *n; Far *f; };
_Static_assert(sizeof(struct Functions) == 6, "mixed code pointers");
int (*postfix_far)(void) __far;
_Static_assert(sizeof(postfix_far) == 4, "postfix qualifies function");
typedef int Default(void);
#if defined(__MEDIUM__) || defined(__LARGE__) || defined(__HUGE__)
_Static_assert(__builtin_types_compatible_p(Far *, Default *), "far default");
#else
_Static_assert(__builtin_types_compatible_p(Near *, Default *), "near default");
#endif
int __far prefix_far(void);
_Static_assert(sizeof(&prefix_far) == 4, "classical far function");
void __far *returned_far_data(void);
_Static_assert(sizeof(&returned_far_data) == sizeof(Default *), "data qualifier stays on return pointee");
