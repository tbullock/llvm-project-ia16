// RUN: %clang_cc1 -triple ia16-unknown-none-elf -fshort-enums -std=c++11 -DIA16 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple i386-unknown-none-elf -fshort-enums -std=c++11 -DI386 -fsyntax-only -verify %s
// expected-no-diagnostics

enum unsigned_char_range { uc_zero = 0, uc_max = 255 };
enum unsigned_short_narrow { usn_zero = 0, usn_max = 32767 };
enum unsigned_short_range { us_zero = 0, us_max = 65535U };

static_assert(__is_same(decltype(+(unsigned_char_range)0), int),
              "unsigned char range promotes to int");
static_assert(__is_same(decltype(+(unsigned_short_narrow)0), int),
              "nonfixed enum promotion follows the enumerator range");
#if defined(IA16)
static_assert(__is_same(decltype(+(unsigned_short_range)0), unsigned int),
              "full unsigned short range promotes to unsigned int");
#elif defined(I386)
static_assert(__is_same(decltype(+(unsigned_short_range)0), int),
              "full unsigned short range promotes to wider int");
#endif
