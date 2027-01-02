#ifndef TINY_H
#define TINY_H

/* Minimal libc replacement: links none of libdos's stdio/printf/malloc and
   follows the program's calling convention (libdos only knows the stack
   convention: never call libc string functions from -C-f code). */

/* tiny_str_len(str): length without the terminator. */
unsigned int tiny_str_len();

/* tiny_str_copy(dst, src): copies incl. terminator; returns a pointer to the
   terminator in dst. */
char *tiny_str_copy();

/* tiny_mem_copy(dst, src, count): copies count bytes. */
void tiny_mem_copy();

/* tiny_con_write(text, length): writes length bytes to DOS handle 1. */
void tiny_con_write();
/* tiny_con_puts(str): writes the zero-terminated str to stdout. */
void tiny_con_puts();

/* tiny_fmt(out, format, ...): %s string, %u unsigned, %d signed, %x byte as
   two hex digits, %i IPv4 from an unsigned char[4]. Returns a pointer to
   the terminator. Every argument must be one int-sized word: cast constants
   above 32767, e.g. (unsigned)65535. */
char *tiny_fmt();

/* tiny_put_hex2(out, value): byte as two uppercase hex digits;
   tiny_put_udec(out, value): unsigned decimal. No terminator; return the
   position past the last digit. */
char *tiny_put_hex2();
char *tiny_put_udec();

#endif
