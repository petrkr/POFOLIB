/* SPDX-License-Identifier: MIT */
#ifndef POFO_GFX_H
#define POFO_GFX_H

#include "pofo.h"

/* 240x64 1 bpp graphics (docs/GFX.md). Coordinates are signed pixels,
   origin top left; all drawing clips to the screen. VRAM copy at B000:0000:
   30 bytes per row, bit 7 = leftmost pixel, 1 = dark. */

#define POFO_GFX_WIDTH      240
#define POFO_GFX_HEIGHT     64
#define POFO_GFX_ROW_BYTES  30
#define POFO_GFX_VRAM_SEG   0xB000

/* Buffers for pofo_gfx_target. */
#define POFO_GFX_FRONT 0        /* the front copy at B000:0000 */
#define POFO_GFX_BACK  0x0780   /* back buffer 0780h-0EFFh */

/* Drawing modes: what happens to the source pixels (rectangle, glyph
   pixels or dark bitmap bits): CLR light, SET dark, XOR invert, PAT take
   pofo_gfx_pattern, COPY write the whole cell/area (source dark, rest
   light). Values above COPY act as COPY. Table: docs/GFX.md. */
#define POFO_GFX_CLR  0
#define POFO_GFX_SET  1
#define POFO_GFX_XOR  2
#define POFO_GFX_PAT  3
#define POFO_GFX_COPY 4

/* pofo_gfx_mode(on): 1 = graphics mode, 0 = text mode (INT 10h). */
void pofo_gfx_mode();

/* pofo_gfx_clear(pattern): fills the buffer; low byte = even rows, high byte
   = odd rows (0x55AA = checkerboard). Ignores the clip. */
void pofo_gfx_clear();

/* pofo_gfx_clip(x0, y0, x1, y1): inclusive clip rectangle for all drawing,
   clamped to the screen; empty (x0 > x1 or y0 > y1) clips everything.
   Default 0, 0, 239, 63. Not applied to clear/flush. */
void pofo_gfx_clip();

/* pofo_gfx_pattern(pattern): POFO_GFX_PAT pattern; low byte = even absolute
   rows, high = odd, bit 7 = leftmost of each aligned 8-pixel byte. */
void pofo_gfx_pattern();

/* pofo_gfx_pixel(x, y, mode) */
void pofo_gfx_pixel();

/* pofo_gfx_hline(x, y, width, mode), pofo_gfx_vline(x, y, height, mode) */
void pofo_gfx_hline();
void pofo_gfx_vline();

/* pofo_gfx_fill(x, y, width, height, mode): filled rectangle (COPY = SET);
   pofo_gfx_rect: same arguments, 1 pixel outline. */
void pofo_gfx_fill();
void pofo_gfx_rect();

/* Fonts: PFF1, no multi-byte fields. Data stays in DS (file loaded by the
   caller or compiled in); gfx reads no files.
     off size  field
      0   4    magic "PFF1"
      4   1    header size H: offset of the glyph data
      5   1    cell width, 1..8
      6   1    cell height
      7   1    first char code
      8   1    last char code
      9   1    layout: 1 = row-major (0 = column-major is rejected)
     10   1    line pitch
     11  16    display name, NUL-padded
     27 ...    later fields, skipped via H
      H  ...    glyphs: (last-first+1) x cell-height bytes, one per row,
               bit 7 = leftmost, 1 = dark.
   Current files have H = 27; locate glyphs via H. */

/* pofo_gfx_font(ptr): sets the font. Returns 0, or nonzero if unsupported
   (previous font stays). Without a font text draws nothing. Loading a font
   file from DOS: docs/DOS.md. */
int pofo_gfx_font();

/* pofo_gfx_text(x, y, string, mode): advance = cell width; source = glyph
   pixels; COPY = opaque cells. Codes outside first..last print '?' (or the
   first glyph). */
void pofo_gfx_text();

/* pofo_gfx_bitmap(x, y, w, h, bits, mask, mode): h rows of (w + 7) / 8
   bytes, bit 7 = leftmost, 1 = dark. mask (same layout, or 0 = all): 1 =
   pixel takes part. Source = dark bits inside the mask; COPY also writes
   the light ones. */
void pofo_gfx_bitmap();

/* pofo_gfx_text_width(string): width in pixels in the current font. */
int pofo_gfx_text_width();

/* pofo_gfx_line_pitch(): line pitch of the current font (0 if none). */
int pofo_gfx_line_pitch();

/* pofo_gfx_target(offset): VRAM offset (segment B000h) of the drawing
   buffer: POFO_GFX_FRONT (default, direct) or POFO_GFX_BACK (1920 B at
   0780h, must not overlap 0000-077Fh). */
void pofo_gfx_target();

/* pofo_gfx_flush(y0, y1): sends rows y0..y1 (inclusive, clipped) to the LCD.
   Target 0: all bytes; back buffer: diff against the front copy, only
   changed spans are sent and copied to the front copy. */
void pofo_gfx_flush();

#endif
