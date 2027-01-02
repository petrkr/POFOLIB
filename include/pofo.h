#ifndef POFO_H
#define POFO_H

/* Atari Portfolio ROM services (INT 60h/61h, see docs/INT60H.md).
   This header holds only the shared macros, enums and error codes; the
   functions are declared in pofo_screen.h, pofo_box.h, pofo_dialog.h,
   pofo_menu.h, pofo_edit.h, pofo_gfx.h, pofo_pff.h, pofo_event.h,
   pofo_rom.h, pofo_sound.h, pofo_disk.h and pofo_serial.h; the
   non-ROM modules are in smartcable.h and tiny.h. */

/* Library version (semver), the single source of truth; pofo.mk reads
   it into $(POFO_VERSION). POFO_VERSION is 0xMMmmpp for #if checks,
   e.g. #if POFO_VERSION < 0x000100 / #error ... / #endif. */
#define POFO_VERSION_MAJOR 0
#define POFO_VERSION_MINOR 0
#define POFO_VERSION_PATCH 1
/* Programs linked with src/pofo_crt0.c hold the 4 bytes 'P', MAJOR,
   MINOR, PATCH at DS:0 (pofo__sig), so no data object sits at NULL and
   a memory dump shows the library version. */
#define POFO_VERSION 0x000001L

/* Generic split of a packed 16-bit value into its two bytes - several
   INT 60h calls pack unrelated things into AH/AL or CH/CL (a screen
   row+col, a menu's top_line+selected item, ...); this is the one
   macro pair for reading either byte back out, whatever it means. */
#define POFO_HIGH_BYTE(value) ((unsigned char)((value) >> 8))
#define POFO_LOW_BYTE(value) ((unsigned char)((value) & 0xff))

#define POFO_QUERY -1    /* "query only" argument of get/set functions */

/* Pack a row and column into the register layout used by INT 60h/AH=09h. */
#define POFO_COORD(row, col) \
    ((((unsigned int)(row) & 0xff) << 8) | ((unsigned int)(col) & 0xff))
#define POFO_COORD_ROW(coord) POFO_HIGH_BYTE(coord)
#define POFO_COORD_COL(coord) POFO_LOW_BYTE(coord)

/* The same packed position in x/y order (x = column, y = row); use
   whichever order reads better, the value is identical. */
#define POFO_XY(x, y) POFO_COORD(y, x)
#define POFO_X(coord) POFO_COORD_COL(coord)
#define POFO_Y(coord) POFO_COORD_ROW(coord)

/* Bytes needed for a pofo_screen_save/restore buffer covering this
   inclusive top_left..bottom_right range (1 byte per cell). */
#define POFO_SCREEN_SIZE(top_left, bottom_right) \
    ((unsigned int)(POFO_COORD_COL(bottom_right) - POFO_COORD_COL(top_left) + 1) * \
     (unsigned int)(POFO_COORD_ROW(bottom_right) - POFO_COORD_ROW(top_left) + 1))

enum pofo_box_style {
    POFO_BOX_SINGLE,
    POFO_BOX_DOUBLE
};

/* Box styles: POFO_BOX_SINGLE / POFO_BOX_DOUBLE (enum pofo_box_style). */
enum pofo_edit_box {
    POFO_EDIT_NO_BOX = 0xff
};

enum pofo_edit_mode {
    POFO_EDIT_MODE_KEEP_ON_ENTRY,
    POFO_EDIT_MODE_CLEAR_ON_ENTRY = 2
};

enum pofo_cursor_mode {
    POFO_CURSOR_OFF,
    POFO_CURSOR_UNDERLINE,
    POFO_CURSOR_BLOCK
};

/* Error codes */
#define POFO_EDIT_TEXT_TOO_LONG -2
#define POFO_NO_MEMORY -1
#define POFO_INVALID_CURSOR_MODE -1
#define POFO_INVALID_SCREEN_MODE -1

#endif
