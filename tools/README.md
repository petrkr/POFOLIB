# Tools

Python 3, standard library only.

## font2c.py

Converts a BDF/PCF (optionally gzip-compressed) bitmap font to PFF1
(format: `include/pofo_gfx.h`). `fontlib.py` is the shared font loader.

    python3 tools/font2c.py FONT -o OUT [-o OUT ...] [--first 32]
            [--last 126] [--pitch N] [--title TEXT] [--name SYMBOL] [--lib]

The format of each `-o` output follows its extension:

- `.pff`: binary PFF1 file.
- `.c`: `unsigned char SYMBOL[]` array (same bytes); starts with
  `#include "<stem>.h"`.
- `.h`: `extern unsigned char SYMBOL[];` with an include guard.

`--lib` (library fonts) makes the `.c` carry an SPDX line, a comment with
the source font (file name, XLFD, original copyright/notice) and the
regeneration command, and no `#include`.

Only layout 1 (cell width <= 8) is written.

## Built-in fonts (module `pff`)

`src/pff/pofo_pff_6x9.c` and `src/pff/pofo_pff_4x6.c` come from the
public-domain X11 misc-fixed fonts; the regeneration command is in each
file's header comment. Declarations: `include/pofo_pff.h`.

Adding a font to the library:

1. Generate `src/pff/pofo_pff_<W>x<H>.c` (run from the repository root):

       python3 tools/font2c.py FONT --lib --name pofo_pff_<W>x<H> \
           --pitch N --title "TITLE" -o src/pff/pofo_pff_<W>x<H>.c

2. Add `extern unsigned char pofo_pff_<W>x<H>[];` (with a comment) to
   `include/pofo_pff.h`.
3. Keep the object name, including `.o`, at most 14 characters and unique
   (ar86 truncates longer member names).
4. Reference it in `tests/link/t_all.c` and regenerate the dependency
   list: `make -C tests/link deps-update`.
