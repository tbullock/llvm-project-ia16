// RUN: %clang_cc1 -triple ia16-unknown-none-elf -fshort-enums -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -fshort-enums -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -DFORCE16 -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -DFORCE16 -fsyntax-only -verify %s
// expected-no-diagnostics

// Exercise the frontend's representation choice for the driver's enum mode.
enum signed8 { s8_min = -128, s8_max = 127 };
enum unsigned8 { u8_min = 0, u8_max = 255 };
enum signed_low { sl_min = -129, sl_max = 127 };
enum signed_high { sh_min = -128, sh_max = 128 };
enum unsigned_high { uh_min = 0, uh_max = 256 };
enum signed16 { s16_min = -32768, s16_max = 32767 };
enum unsigned16 { u16_min = 0, u16_max = 65535U };

#ifdef FORCE16
#define SMALL_SIZE 2
#else
#define SMALL_SIZE 1
#endif

#define CHECK_SIZE(E, S) _Static_assert(sizeof(enum E) == S, #E " width")
CHECK_SIZE(signed8, SMALL_SIZE);
CHECK_SIZE(unsigned8, SMALL_SIZE);
CHECK_SIZE(signed_low, 2);
CHECK_SIZE(signed_high, 2);
CHECK_SIZE(unsigned_high, 2);
CHECK_SIZE(signed16, 2);
CHECK_SIZE(unsigned16, 2);

_Static_assert((enum signed8)-1 < 0, "signed 8-bit representation");
_Static_assert((enum unsigned8)-1 > 0, "unsigned 8-bit representation");
_Static_assert((enum signed16)-1 < 0, "signed 16-bit representation");
_Static_assert((enum unsigned_high)-1 > 0,
               "unsigned short compatible type preserves C values");
_Static_assert(__builtin_types_compatible_p(__typeof__(+(enum unsigned_high)0),
                                            unsigned int),
               "unsigned short compatible type promotes to unsigned int");
_Static_assert((enum unsigned16)0 - 1 > 0,
               "full-range unsigned 16-bit enum promotes to unsigned int");
#ifdef FORCE16
_Static_assert(__builtin_types_compatible_p(enum unsigned16, unsigned int),
               "unsigned 16-bit representation");
#else
_Static_assert(__builtin_types_compatible_p(enum unsigned16, unsigned short),
               "unsigned 16-bit representation");
#endif
_Static_assert((enum signed8)-128 == -128, "signed 8-bit minimum");
_Static_assert((enum unsigned8)255 == 255, "unsigned 8-bit maximum");
_Static_assert((enum signed16)-32768 == -32768, "signed 16-bit minimum");
_Static_assert((enum unsigned16)65535U == 65535U, "unsigned 16-bit maximum");
