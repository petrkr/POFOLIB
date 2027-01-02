/* SPDX-License-Identifier: MIT */
#ifndef POFO_GFX_H
#define POFO_GFX_H

#include "pofo.h"

/* 240x64 1 bpp graphics on the Portfolio LCD.
   The video RAM copy at B000:0000 is row-major, 30 bytes per row, bit 7 =
   leftmost pixel, 1 = dark. Drawing goes to the buffer selected by
   pofo_gfx_target (default 0 = the copy at B000:0000, which is what the
   LCD shows after a flush); all drawing functions clip to the screen.
   pofo_gfx_flush() sends rows
   to the LCD controller. Coordinates are signed pixels, origin top left. */

#define POFO_GFX_WIDTH      240
#define POFO_GFX_HEIGHT     64
#define POFO_GFX_ROW_BYTES  30
#define POFO_GFX_VRAM_SEG   0xB000

/* Buffers for pofo_gfx_target. */
#define POFO_GFX_FRONT 0        /* the front copy at B000:0000 */
#define POFO_GFX_BACK  0x0780   /* back buffer 0780h-0EFFh */

/* Drawing modes. Every drawing function draws "source pixels through a
   mask"; the mode says what happens to the source pixels:
     CLR   become light            SET   become dark
     XOR   are inverted            PAT   take the pattern (pofo_gfx_pattern)
     COPY  the whole cell / area is written: source pixels dark, the
           rest of it light
   The source is the rectangle (fill, hline, vline, rect, pixel), the
   glyph pixels (text) or the dark bits (bitmap). Pixels outside the
   source / mask / clip are never touched, except by COPY inside the
   text cell or the bitmap mask. Values above POFO_GFX_COPY behave as
   POFO_GFX_COPY in every function. */
#define POFO_GFX_CLR  0
#define POFO_GFX_SET  1
#define POFO_GFX_XOR  2
#define POFO_GFX_PAT  3
#define POFO_GFX_COPY 4

/* pofo_gfx_mode(on): 1 = graphics mode, 0 = text mode (INT 10h). */
void pofo_gfx_mode();

/* pofo_gfx_clear(pattern): fills the buffer; the low byte of pattern is
   used for even rows, the high byte for odd rows (0x55AA = checkerboard). */
void pofo_gfx_clear();

/* pofo_gfx_clip(x0, y0, x1, y1): clip rectangle, inclusive corners, applied
   by every drawing function (fill, hline, vline, rect, pixel, text, bitmap).
   Coordinates are clamped to the screen; x0 > x1 or y0 > y1 (after
   clamping) clips everything. Default and reset: 0, 0, 239, 63. The clip
   does not affect pofo_gfx_clear or pofo_gfx_flush. */
void pofo_gfx_clip();

/* pofo_gfx_pattern(pattern): pattern of POFO_GFX_PAT fills: the low byte
   is the pixel row for even y, the high byte for odd y (absolute screen
   rows, bit 7 = leftmost of each aligned 8-pixel byte; 0x55AA =
   checkerboard). */
void pofo_gfx_pattern();

/* pofo_gfx_pixel(x, y, mode) */
void pofo_gfx_pixel();

/* pofo_gfx_hline(x, y, width, mode), pofo_gfx_vline(x, y, height, mode) */
void pofo_gfx_hline();
void pofo_gfx_vline();

/* pofo_gfx_fill(x, y, width, height, mode): filled rectangle, byte-wise
   with edge masks (the whole rectangle is the source, so COPY = SET). pofo_gfx_rect:
   same arguments, 1 pixel outline. */
void pofo_gfx_fill();
void pofo_gfx_rect();

/* Fonts: PFF1 ("portfolio font format"), all multi-byte-free, so there
   is no endianness. The caller keeps the data in DS (loaded from a
   .PFF file or a compiled-in array); gfx never reads files.

     off size  field
      0   4    magic "PFF1"
      4   1    header size H: offset of the glyph data from the start
      5   1    cell width in pixels, 1..8
      6   1    cell height in pixels (rows per glyph)
      7   1    first character code
      8   1    last character code
      9   1    layout: 1 = row-major (supported). 0 = column-major is
               reserved and rejected by pofo_gfx_font().
     10   1    line pitch in pixels (distance between text lines)
     11  16    display name, NUL-padded (shown by a settings tool)
     27 ...    further fields added by later versions, skipped via H
      H  ...    glyph data: (last-first+1) glyphs, each cell-height
               bytes, one byte per row, leftmost pixel = bit 7, 1 = dark
               (cell width <= 8, unused low bits 0).
   Current files have H = 27. Readers must locate glyph data via H. */

/* pofo_gfx_font(ptr): sets the current font (PFF1 data in DS, must stay
   valid). Returns 0 on success, nonzero if ptr is not a supported font
   (the previous font remains active). Until set, text draws nothing. */
int pofo_gfx_font();

/* pofo_gfx_text(x, y, string, mode): draws with the current font, cell
   by cell (advance = cell width). The source pixels are the glyph
   pixels: SET dark, CLR light, XOR inverted, PAT pattern (use CLR or XOR
   on a dark bar for light text). COPY is opaque text: the whole cell
   (clipped) is written, glyph dark, background light. Codes outside
   first..last print '?' (or the first glyph if '?' is not in the font). */
void pofo_gfx_text();

/* pofo_gfx_bitmap(x, y, w, h, bits, mask, mode): draws a w x h bitmap at
   (x, y), clipped: h rows of (w + 7) / 8 bytes, leftmost pixel = bit 7.
   bits: 1 = dark. mask (same layout, or 0): 1 = the pixel takes part,
   0 = the pixel underneath stays; mask 0 = all pixels. The source
   pixels are the dark bits inside the mask: CLR / SET / XOR / PAT act on
   them only; COPY draws the dark and the light pixels inside the mask. */
void pofo_gfx_bitmap();

/* pofo_gfx_text_width(string): width in pixels in the current font. */
int pofo_gfx_text_width();

/* pofo_gfx_line_pitch(): line pitch of the current font (0 if none). */
int pofo_gfx_line_pitch();

/* pofo_gfx_target(offset): VRAM offset (in segment B000h) that all drawing
   functions write to. Default POFO_GFX_FRONT = 0 = the front copy itself (direct drawing).
   With a non-zero target (POFO_GFX_BACK = 0x0780, a 1920 B back buffer that
   must not overlap 0000-077Fh) drawing goes to the back buffer. */
void pofo_gfx_target();

/* pofo_gfx_flush(y0, y1): sends buffer rows y0..y1 (inclusive, clipped)
   to the LCD controller. Target 0: all bytes of the rows. Target != 0:
   diff flush, the rows of the back buffer are compared with the front
   copy at B000:0000 (= what the LCD shows), only changed spans are sent
   and copied to the front copy. */
void pofo_gfx_flush();

#endif
