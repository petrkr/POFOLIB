#ifndef TINY_H
#define TINY_H

/* Minimal libc replacement. These are the only string/console routines
   the program links, so nothing from libdos's stdio, printf or malloc
   gets pulled into the .COM. They follow whatever calling convention
   the rest of the program is compiled with (see the __FIRST_ARG_IN_AX__
   blocks in src/), unlike libdos.a which only knows the plain stack
   convention - so never call libc string functions from C code
   compiled with -C-f, use these. */

/* tiny_str_len(str): length without the terminator. */
unsigned int tiny_str_len();

/* tiny_str_copy(dst, src): copies src including its terminator; returns
   a pointer to the terminator written in dst, so appends chain
   naturally. */
char *tiny_str_copy();

/* tiny_mem_copy(dst, src, count): copies count bytes; no return value. */
void tiny_mem_copy();

/* DOS handle 1 (stdout) write - exactly what printf/fwrite ended up
   doing through stdio, minus the buffering.
   tiny_con_write(text, length): writes length bytes; no return value. */
void tiny_con_write();
/* tiny_con_puts(str): writes the zero-terminated str to stdout (no
   newline added); no return value. */
void tiny_con_puts();

/* Tiny sprintf: tiny_fmt(out, format, ...). Conversions: %s string,
   %u unsigned int, %d signed int, %x byte as two uppercase hex digits,
   %i IPv4 dotted quad from an unsigned char[4]. Writes the terminator
   and returns a pointer to it. Every argument must be one int-sized
   word: a decimal constant above 32767 is a long in C (4 bytes) and
   shifts the following arguments - cast it, e.g. (unsigned)65535. */
char *tiny_fmt();

/* Number formatting (uses the 8086 DIV, no libc helper): tiny_put_hex2(out, value),
   tiny_put_udec(out, value). Both write into out (no terminator) and
   return the position past the last digit. Hex is a byte as two
   uppercase digits; decimal is unsigned without leading zeros. */
char *tiny_put_hex2();
char *tiny_put_udec();

#endif
