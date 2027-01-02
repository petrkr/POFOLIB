#ifndef POFO_H
#define POFO_H

/* Atari Portfolio ROM services (INT 60h/61h). Shared macros, enums and
   error codes; functions are in pofo_<module>.h, smartcable.h, tiny.h.
   Overview: docs/API.md. */

/* Library version (semver), single source of truth; pofo.mk reads it into
   $(POFO_VERSION). POFO_VERSION is 0xMMmmpp for #if checks. */
#define POFO_VERSION_MAJOR 1
#define POFO_VERSION_MINOR 0
#define POFO_VERSION_PATCH 0
/* Programs linked with src/pofo_crt0.c hold 'P', MAJOR, MINOR, PATCH at
   DS:0 (pofo__sig). */
#define POFO_VERSION ((POFO_VERSION_MAJOR * 0x10000L) | \
                      (POFO_VERSION_MINOR << 8) | POFO_VERSION_PATCH)

/* Split a packed 16-bit value into its high / low byte. */
#define POFO_HIGH_BYTE(value) ((unsigned char)((value) >> 8))
#define POFO_LOW_BYTE(value) ((unsigned char)((value) & 0xff))

#define POFO_QUERY -1    /* "query only" argument of get/set functions */

/* Packed position, high byte row, low byte column (INT 60h layout). */
#define POFO_COORD(row, col) \
    ((((unsigned int)(row) & 0xff) << 8) | ((unsigned int)(col) & 0xff))
#define POFO_COORD_ROW(coord) POFO_HIGH_BYTE(coord)
#define POFO_COORD_COL(coord) POFO_LOW_BYTE(coord)

/* Same value in x/y order (x = column, y = row). */
#define POFO_XY(x, y) POFO_COORD(y, x)
#define POFO_X(coord) POFO_COORD_COL(coord)
#define POFO_Y(coord) POFO_COORD_ROW(coord)

/* Bytes for a pofo_screen_save/restore buffer of this inclusive range. */
#define POFO_SCREEN_SIZE(top_left, bottom_right) \
    ((unsigned int)(POFO_COORD_COL(bottom_right) - POFO_COORD_COL(top_left) + 1) * \
     (unsigned int)(POFO_COORD_ROW(bottom_right) - POFO_COORD_ROW(top_left) + 1))

enum pofo_box_style {
    POFO_BOX_SINGLE,
    POFO_BOX_DOUBLE
};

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
