/* Shared helpers for the MAME test programs. Everything is static so each
   program only carries what it uses. K&R style like the library. */
#ifndef T_UTIL_H
#define T_UTIL_H

#include "pofo.h"
#include "pofo_screen.h"
#include "tiny.h"

/* Rows 1..6, full width: the area every interactive test saves/restores
   so the BEGIN line (row 0) and the END/prompt lines survive. */
#define T_AREA_TL POFO_COORD(1, 0)
#define T_AREA_BR POFO_COORD(6, 39)
#define T_AREA_SIZE 240

static char t_line[48];

/* Blocking BIOS keyboard read (INT 16h AH=0), returns AX. */
static int t_getkey()
{
#asm
    xor ah,ah
    int 0x16
#endasm
}

#endif
