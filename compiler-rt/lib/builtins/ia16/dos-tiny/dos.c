/* Minimal DOS tiny hosted calls used by the tiny hosted program.
   DOS function 40h writes an exact byte count to a handle. */
#include <stddef.h>

extern int write(int handle, const void *buffer, unsigned count);

unsigned strlen(const char *text) {
  unsigned length = 0;
  while (text[length])
    ++length;
  return length;
}

int putchar(int ch) {
  unsigned char byte = (unsigned char)ch;
  return write(1, &byte, 1) == 1 ? byte : -1;
}

int puts(const char *text) {
  unsigned length = strlen(text);
  if (write(1, text, length) != (int)length || putchar('\n') < 0)
    return -1;
  return 0;
}
