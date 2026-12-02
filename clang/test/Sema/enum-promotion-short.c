// RUN: %clang_cc1 -triple ia16-unknown-none-elf -fshort-enums -DIA16 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple i386-unknown-none-elf -fshort-enums -DI386 -fsyntax-only -verify %s
// expected-no-diagnostics

enum unsigned_char_range { uc_zero = 0, uc_max = 255 };
enum unsigned_short_narrow { usn_zero = 0, usn_max = 32767 };
enum unsigned_short_range { us_zero = 0, us_max = 65535U };

_Static_assert((enum unsigned_char_range)0 - 1 < 0,
               "unsigned char range promotes to int");

#if defined(IA16)
_Static_assert((enum unsigned_short_narrow)-1 > 0,
               "unsigned short compatible type preserves C values");
_Static_assert(
    __builtin_types_compatible_p(__typeof__(+(enum unsigned_short_narrow)0),
                                 unsigned int),
    "unsigned short compatible type promotes to unsigned int");
_Static_assert((enum unsigned_short_range)0 - 1 > 0,
               "full unsigned short range promotes to unsigned int");
#elif defined(I386)
_Static_assert((enum unsigned_short_narrow)0 - 1 < 0,
               "unsigned short promotes to wider int");
_Static_assert((enum unsigned_short_range)0 - 1 < 0,
               "unsigned short range promotes to wider int");
#endif
