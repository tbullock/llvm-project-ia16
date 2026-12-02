// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=small -verify -emit-llvm -o /dev/null %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -verify -emit-llvm -o /dev/null %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -O2 -verify -emit-llvm -o /dev/null %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=huge -Os -verify -emit-llvm -o /dev/null %s
// Do not normalize an out-of-range physical result into a valid/null encoding.
char __huge *above = (char __huge *)0xffff000fUL + 1; // expected-error {{initializer element is not a compile-time constant}}
char __huge *below = (char __huge *)0 - 1; // expected-error {{initializer element is not a compile-time constant}}
char __huge *wide = (char __huge *)0x12340020UL + 0xffffffffffffffffULL; // expected-error {{initializer element is not a compile-time constant}} expected-warning {{refers past the last possible element}}
struct HugeStruct { char first[32768], second[32768]; char member; };
char __huge *member_above = &((struct HugeStruct __huge *)0xf0000000UL)->member; // expected-error {{initializer element is not a compile-time constant}}
