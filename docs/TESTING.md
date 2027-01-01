# Testing POFOLIB

Two levels, both under `tests/`:

| level | what | needs | command |
| --- | --- | --- | --- |
| `tests/link` | host-side build checks of the library | bcc, ld86, ar86 (dev86) | `make -C tests` |
| `tests/mame` | the real ROM calls, run in an emulated Portfolio | MAME + `pofo` ROM set, mtools, python3 | `make -C tests mame` |

`make -C tests` (= `all`) runs only the link tests. `mame` is a separate
target because it needs MAME and ROM images that are not in the repository
(see [CI notes](#8-ci-notes)). `make -C tests mame` builds
(`make -C tests/mame`) and then runs pytest (`make -C tests/mame test`).

## 1. Overview

### tests/link

Builds the library with the 8 consumer configurations (`-0 -Md` with/without
`-C-c`, `-C-f`, `-O`) and checks (see the header of `tests/link/Makefile`):

- **matrix**: archive builds and `t_all` links in every configuration, with no
  compiler warnings.
- **headers**: every `include/*.h` compiles alone and when included twice.
- **structure**: one public symbol per object, unique member names (ar86
  truncates names to 14 characters).
- **deps**: the imports of every object match `tests/link/deps.txt`. After an
  intended change run `make -C tests/link deps-update` and review the diff.
- **granularity**: every public function links only itself plus its
  dependency closure (nothing unrelated is pulled in).
- `sizes`: informational per-member size table, not a test.

Nothing is executed; this level cannot say whether the ROM does what the
library expects.

### tests/mame

Runs small DOS programs (`tests/mame/progs/*.c`) in stock MAME (`pofo` driver)
through POFOTEST and compares what appears on the 40x8 text screen (HD61830 VRAM). It covers
what only the ROM can tell: INT 60h/61h behaviour, drawn geometry, register
preservation (default and `-C-c -C-f` builds), blocking calls driven with key
presses. See the table in `tests/mame/README.md` for the current programs.

## 2. MAME harness

`tests/mame` uses POFOTEST (`POFOTEST ?= ../../../POFOTEST` in
`tests/mame/Makefile`), a separate Atari Portfolio test framework: it starts
and controls MAME (Lua command server, no `-console` pipe), boots it to the
DOS prompt, reads the screen from VRAM, presses keys, keeps every run
isolated and provides the pytest fixtures. Its README describes the
internals, run modes and all options; this document covers only what is
specific to POFOLIB.

- One headless MAME per pytest session, fresh NVRAM, the A: card attached.
  Only one POFOTEST MAME runs at a time.
- Run directory: `tests/mame/build/run/<stamp>/` with `artifacts/<test>/`
  (screenshots, screen text, raw VRAM), `console.log`, `ctl.log`. NVRAM is
  deleted at the end unless `POFOTEST_KEEP_RUN=1`. `~/.mame` is never used.
- `conftest.py` loads `pofotest.pytest_plugin`; `pytest.ini` sets the card
  (`pofotest_card = build/ccma_ram`) and `pofotest_exp = smartcable`.

## 3. Card

- `make -C tests/mame` builds the programs and the card with
  `pofotest_card`: `build/ccma_ram` (128 KiB FAT12, attached as `-ccma ram`)
  plus `build/ccma_ram.id`. `AUTOEXEC.BAT` prints `POFOTEST <id>` (sha1 of
  the `.COM` files); the boot checks it, so a stale card fails clearly.
- `RUN.BAT`: `CLS`, `ECHO BEGIN %1`, `%1`, `ECHO END %1`. Programs run as
  `A:RUN <NAME>` (plain `RUN` is a DIP DOS built-in).
- Names: `progs/t_foo.c` becomes `TFOO.COM` (underscores removed, uppercased)
  because natkeyboard cannot type `_`. DOS 8.3 applies. Every program is built
  twice (see Variants below): `<NAME>.COM` and `<NAME>C.COM`.
- **Screen budget**: 40x8. BEGIN is row 0; after END DOS prints a blank row
  and the `a>` prompt. To avoid scrolling BEGIN away a program may use at most
  **4 output rows** (rows 1..4, END lands on row 5). Programs that clear the
  screen or need more rows use `run_com(name, check_begin=False)`.
- Interactive programs (dialogs, menus, line edit) draw over rows 1..6: they
  save that area first (`T_AREA_TL/BR/SIZE` in `t_util.h`), restore it when
  done and print their results at row 1.

## 4. Writing a test

**C program** (`tests/mame/progs/t_foo.c`):

- Include `t_util.h` (pulls `pofo.h`, `pofo_screen.h`, `tiny.h`; provides
  `t_line` buffer, `t_getkey()` = BIOS INT 16h AH=0, the area macros). K&R
  style like the library, no libc stdio.
- Output with `tiny_fmt` + `tiny_con_puts`, lines ending in `\r\n`, at most 4
  rows, one fact per line so pytest can compare whole lines.
- Programs that block (dialogs, menu, edit) just call the library; pytest sends
  the keys. Do not put a blind `t_getkey()` where nothing tells pytest when to
  press: print something or draw something recognisable first.
- Every `progs/*.c` is built in both calling conventions automatically
  (see Variants below); `__CALLER_SAVES__` / `__FIRST_ARG_IN_AX__` are defined
  in the `CC` build (use `#ifdef` for expectations that differ, and for any
  `#asm` that reads arguments). Keep base names <= 7 characters without `_`
  so `<NAME>C` still fits 8.

**Variants.** The `Makefile` builds each program twice and links it against
the matching library instance: `DEF` = `-0 -Md -O` -> `build/lib`,
`<NAME>.COM`; `CC` = `-0 -Md -O -C-c -C-f` -> `build/libc`, `<NAME>C.COM`.
`CC` programs link with `-x` and `src/pofo_crt0.c` as their startup:
bcc's DOS startup needs SI preserved across `main`, which `-C-c` code does
not guarantee. `pofo_crt0` also places the 4-byte signature `pofo__sig`
first in the data segment, so DS:0 holds `'P'`, `POFO_VERSION_MAJOR`,
`_MINOR`, `_PATCH` (from `include/pofo.h`): no data object at NULL, and a
memory dump identifies the library version (checked in `test_gfx.py`).
Variants are POFOLIB's own (POFOTEST runs exactly the name it is given):
the `variant` fixture in `conftest.py` (`DEF`/`CC`) is requested by
`com`/`run_com`, so every test using them runs for both builds (test ids end
in `[DEF]`/`[CC]`) with the same expectations; `com.start("TFOO")` takes the
base name and runs the variant's file. A failure in only one variant points at
a library bug in that calling convention. If a test needs state shared between
its variants (see `test_dialog.py`) key it by `variant`. Both variants live on
one card (128 KiB capacity).

**pytest side** (`tests/mame/test_foo.py`):

- `run_com(name, check_begin=True)` runs a program to completion and returns
  the rows between BEGIN and END as `Rows` (list of str; `.raw` = 320 raw VRAM
  bytes, `.all` = all 8 text rows, `.raw_row(r)` = 40 raw bytes of row r,
  `.box_extent(row, col)` = bottom-right of the box whose top-left corner is
  at (row, col), absolute screen positions).
- `com` for interactive programs: `start(name)`, `wait(text)` (poll until text
  is on screen; raises on timeout), `snap(rows=None, label=None)` (screenshot
  + screen text + raw VRAM into the artifacts dir), `key("enter"|"esc"|"down"|
  "up"|"left"|"right"|"space"|"backspace")`, `m.keys.type_line("text")` (typed
  text followed by Enter), `finish(name=None, check_begin=True)`.
- `mame` is the session's MAME (`mame.screen`, `mame.keys`, `mame.memory`);
  `smartcable` is the host side of the smartcable device (skips the test when
  the session runs without `-exp smartcable`).
- Box glyph codes: `from pofotest.mame.screen import SINGLE, DOUBLE`
  (top-left, top-right, bottom-left, bottom-right, horizontal, vertical).
- Each `com` verifies the DOS prompt is back (a failed test may leave a
  program waiting: it tries Esc/Enter, else aborts the session).

Example (`progs/t_hello.c` becomes `THELLO.COM`):

```c
#include "t_util.h"

int main()
{
    tiny_fmt(t_line, "N=%u H=%x\r\n", 65535, 0xAB);
    tiny_con_puts(t_line);
    return 0;
}
```

```python
def test_hello(run_com):
    rows = run_com("THELLO")
    assert rows[0] == "N=65535 H=AB"
```

```
make -C tests/mame && make -C tests/mame test PYTEST_ARGS="-k hello"
```

A test with keys (menu sketch):

```python
def test_menu_pick(com):
    com.start("TMENU")
    com.wait("Three")           # menu is drawn
    com.key("down")
    com.key("enter")
    rows = com.finish()
    assert rows[0] == "SEL 0 1"
```

## 5. Smartcable tests (optional)

`test_smartcable.py` needs a MAME build with the smartcable expansion device
(TCP 127.0.0.1:9997). Run with `MAME=<path to that mame binary>`: the session
then uses `-exp smartcable`. With a MAME without the device the tests are
skipped.

    MAME=/path/to/mame make -C tests mame

## 6. Debugging

- `POFOTEST_MODE=window make -C tests/mame test` shows the emulator window (do
  not touch the keyboard while it runs: real input reaches the emulated
  machine); `POFOTEST_HOLD=1` keeps it open at the end.
- `POFOTEST_MODE=attach POFOTEST_ATTACH=<run dir>` runs the tests against a
  MAME started by hand with `python -m pofotest start` (see the POFOTEST
  README for its `screen`/`press`/`type`/`lua` commands).
- `PYTEST_ARGS="-x -k name"` selects tests. `POFOTEST_KEEP_RUN=1` keeps
  `<run>/nvram`.
- Artifacts: `build/run/<latest>/artifacts/<test>/` has screenshots, screen
  text and raw VRAM; `final` is the screen after END. A failing assert message
  prints the rows. `console.log` / `ctl.log` hold MAME's output and the
  command dialogue.

## 7. Environment variables

| variable | default | meaning |
| --- | --- | --- |
| `MAME` | `mame` | MAME binary (a build with the smartcable device enables `test_smartcable.py`) |
| `MAME_ROMPATH` | `~/.mame/roms` | ROM path (must contain `pofo/`) |
| `POFOTEST` | `../../../POFOTEST` | POFOTEST checkout (make variable) |
| `POFOTEST_MODE` | `headless` | `window` or `attach` |
| `POFOTEST_HOLD` | unset | `1`: keep the window open at the end |
| `POFOTEST_ATTACH` | unset | run dir for `attach` mode |
| `POFOTEST_TIMEOUT` | `240` | session wall-clock limit (s) |
| `POFOTEST_KEEP_RUN` | unset | `1`: keep `<run>/nvram` after the session |
| `PYTEST_ARGS` | empty | extra pytest arguments for `make test` |
| `BCC`, `AR86`, `LD86`, `NM86`, `SIZE86`, `LDLIBDIR` | tool defaults | toolchain overrides for the link tests and `pofo.mk` |

## 8. CI notes

- Link tests: package `dev86` (bcc, as86, ld86, ar86, nm86, size86). No other
  dependency; run `make -C tests`.
- MAME tests: `mame` (0.289-compatible), `mtools`, python3 with `venv`, a
  POFOTEST checkout. `make -C tests/mame pofotest-venv` creates
  `tests/mame/.venv` with pytest and POFOTEST (never install pip packages
  system-wide).
- The `pofo` ROM set (`pofo/c101781-007.u3`, `c101782-007.u4`,
  `c101783-001a-01.u3`, `hd61830.bin`) is not in the repository and must come
  from a private source (CI secret / private artifact repository); point
  `MAME_ROMPATH` at its parent directory. The `hd61830.bin` "NEEDS REDUMP"
  warning is expected and suppressed.
- No NVRAM image is needed: every run boots clean from the generated card.
- Typical job: `make -C tests && make -C tests/mame pofotest-venv && make -C
  tests mame`. A MAME session takes a few seconds; `POFOTEST_TIMEOUT` bounds a
  hang. Keep `tests/mame/build/run/*` as job artifacts.
