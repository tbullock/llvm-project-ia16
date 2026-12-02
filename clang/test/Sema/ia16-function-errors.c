// RUN: %clang_cc1 -triple ia16-unknown-none-elf -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -fsyntax-only -verify %s

int conflict(void) __near __far; // expected-error {{multiple address spaces}}
int reverse(void) __far __near; // expected-error {{multiple address spaces}}
int (*pointer_conflict)(void) __near __far; // expected-error {{multiple address spaces}}
int (*pointer_reverse)(void) __far __near; // expected-error {{multiple address spaces}}
void huge_function(void) __huge; // expected-error {{function type may not be qualified with an address space}}
void stack_function(void) __seg_ss; // expected-error {{function type may not be qualified with an address space}}
void wrong_irq(int) __attribute__((interrupt)); // expected-error {{IA-16 interrupt function must have void return type and no parameters}}
int wrong_irq2(void) __attribute__((interrupt)); // expected-error {{IA-16 interrupt function must have void return type and no parameters}}
int wrong_attribute __attribute__((restore_ds)); // expected-error {{only applies to functions}}
void wrong_section(void) __near __attribute__((far_section)); // expected-error {{only applies to far functions}}
void handler(void) __attribute__((interrupt));
void call_handler(void) { handler(); } // expected-error {{interrupt service routine cannot be called directly}}
typedef int (*const ConstPointer)(void);
ConstPointer const_far __far = 0; // expected-note {{variable 'const_far' declared const here}}
void assign_const(void) { const_far = 0; } // expected-error {{cannot assign to variable}}

int near_redecl(void) __near; // expected-note {{previous declaration}}
int near_redecl(void) __far; // expected-error {{conflicting types}}
int far_redecl(void) __far; // expected-note {{previous declaration}}
int far_redecl(void) __near; // expected-error {{conflicting types}}
int far_definition(void) __near; // expected-note {{previous declaration}}
int far_definition(void) __far { return 1; } // expected-error {{conflicting types}}
int near_definition(void) __far; // expected-note {{previous declaration}}
int near_definition(void) __near { return 1; } // expected-error {{conflicting types}}
