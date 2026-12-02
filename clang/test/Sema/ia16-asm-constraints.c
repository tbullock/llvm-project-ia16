// RUN: %clang_cc1 -triple ia16-pc-dos-elf -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i80286 -fsyntax-only -verify %s
void rejected(int x) {
  asm("" : : "I"(-1)); // expected-error {{value '-1' out of range for constraint 'I'}}
  asm("" : : "I"(32)); // expected-error {{value '32' out of range for constraint 'I'}}
  asm("" : : "J"(1)); // expected-error {{value '1' out of range for constraint 'J'}}
  asm("" : : "K"(-129)); // expected-error {{value '-129' out of range for constraint 'K'}}
  asm("" : : "K"(128)); // expected-error {{value '128' out of range for constraint 'K'}}
  asm("" : : "L"(-1)); // expected-error {{value '-1' out of range for constraint 'L'}}
  asm("" : : "L"(256)); // expected-error {{value '256' out of range for constraint 'L'}}
  asm("" : "=x"(x)); // expected-error {{invalid output constraint '=x' in asm}}
  asm("" : : "f"(x)); // expected-error {{invalid input constraint 'f' in asm}}
  asm("" : : : "eax"); // expected-error {{unknown register name 'eax' in asm}}
  asm("" : : : "fs"); // expected-error {{unknown register name 'fs' in asm}}
}

void wrong_size(long x, char c, long long big) {
  asm("" : "+a"(x)); // expected-error {{invalid output size for constraint '+a'}}
  asm("" : : "S"(c)); // expected-error {{invalid input size for constraint 'S'}}
  asm("" : : "r"(x)); // expected-error {{invalid input size for constraint 'r'}}
  asm("" : "+A"(big)); // expected-error {{invalid output size for constraint '+A'}}
}

void narrow_out_of_range(void) {
  asm("" : : "K"((unsigned char)255)); // expected-error {{value '255' out of range for constraint 'K'}}
  asm("" : : "I"((unsigned char)255)); // expected-error {{value '255' out of range for constraint 'I'}}
  asm("" : : "L"((signed char)-1)); // expected-error {{value '-1' out of range for constraint 'L'}}
}
