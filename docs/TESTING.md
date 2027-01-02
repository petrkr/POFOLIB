# Testing POFOLIB

| level | what | needs | command |
| --- | --- | --- | --- |
| `tests/link` | host-side build checks | bcc, ld86, ar86 (dev86) | `make -C tests` |
| `tests/mame` | real ROM calls in an emulated Portfolio | MAME + `pofo` ROM set, mtools, python3 | `make -C tests mame` |

`make -C tests` runs only the link tests; `mame` builds (`make -C tests/mame`)
and runs pytest (`make -C tests/mame test`).

## 1. Link tests

8 consumer configurations (`-0 -Md` with/without `-C-c`, `-C-f`, `-O`); see
`tests/link/Makefile`:
- **matrix**: archive builds and `t_all` links in every configuration, no
  compiler warnings.
- **headers**: each `include/*.h` compiles alone and included twice.
- **docs**: every function declared in `include/*.h` has a comment right
  above it (or belongs to a contiguous group under one comment).
- **structure**: one public symbol per object, member names unique at 14
  characters.
- **deps**: object imports match `tests/link/deps.txt` (after an intended
  change: `make -C tests/link deps-update`, review the diff).
- **granularity**: every public function links only itself plus its closure.
- `sizes`: informational size table.

Nothing is executed.

## 2. MAME tests

Small DOS programs (`tests/mame/progs/*.c`) run in stock MAME (`pofo` driver)
through POFOTEST (`POFOTEST ?= ../../../POFOTEST`), a separate Portfolio test
framework (MAME control, screen/VRAM reading, key presses, pytest fixtures;
see its README). Pytest compares the 40x8 text screen; it covers INT 60h/61h
behaviour, drawn geometry, register preservation in both conventions and
blocking calls driven by keys.

- One headless MAME per session, fresh NVRAM, A: card attached; only one
  POFOTEST MAME at a time.
- Run dir `tests/mame/build/run/<stamp>/`: `artifacts/<test>/` (screenshots,
  screen text, raw VRAM), `console.log`, `ctl.log`. `~/.mame` is never used.
- `conftest.py` loads `pofotest.pytest_plugin`; `pytest.ini` sets the card
  (`pofotest_card = build/ccma_ram`) and `pofotest_exp = smartcable`.

### Card

- `make -C tests/mame` builds the programs and `build/ccma_ram` (128 KiB
  FAT12, `-ccma ram`) plus `build/ccma_ram.id`. `AUTOEXEC.BAT` prints
  `POFOTEST <id>` (sha1 of the `.COM` files); a stale card fails the boot.
- `RUN.BAT`: `CLS`, `ECHO BEGIN %1`, `%1`, `ECHO END %1`. Run as
  `A:RUN <NAME>` (plain `RUN` is a DIP DOS built-in).
- `progs/t_foo.c` becomes `TFOO.COM` (no `_`: natkeyboard cannot type it;
  8.3 names). Base names <= 7 chars so `<NAME>C.COM` fits.
- **Screen budget** 40x8: BEGIN is row 0, END lands on row 5 after at most 4
  output rows. Programs that clear the screen or need more use
  `run_com(name, check_begin=False)`.
- Interactive programs draw over rows 1..6: save the area first
  (`T_AREA_TL/BR/SIZE` in `t_util.h`), restore it, print results at row 1.

### Variants

Every program is built twice: `DEF` = `-0 -Md -O` -> `build/lib`,
`<NAME>.COM`; `CC` = `-0 -Md -O -C-c -C-f` -> `build/libc`, `<NAME>C.COM`.
- `CC` links with `-x` and `src/pofo_crt0.c` (bcc's DOS startup needs SI
  preserved across `main`, which `-C-c` code does not guarantee). `pofo_crt0`
  puts `pofo__sig` first in DS: `'P'`, `POFO_VERSION_MAJOR/MINOR/PATCH`
  (checked in `test_gfx.py`).
- `CC` defines `__CALLER_SAVES__` / `__FIRST_ARG_IN_AX__` (use `#ifdef` for
  differing expectations and `#asm` argument reads).
- The `variant` fixture (`DEF`/`CC`) is requested by `com`/`run_com`, so each
  test runs twice (ids `[DEF]`/`[CC]`) with the same expectations;
  `com.start("TFOO")` takes the base name. A failure in one variant points to
  a calling-convention bug. State shared between variants (`test_dialog.py`):
  key it by `variant`.

### Writing a test

C program (`progs/t_foo.c`): include `t_util.h` (pulls `pofo.h`,
`pofo_screen.h`, `tiny.h`; `t_line` buffer, `t_getkey()` = INT 16h AH=0).
K&R style, no libc stdio. Output via `tiny_fmt` + `tiny_con_puts`, lines end
in `\r\n`, at most 4 rows, one fact per line. Blocking programs just call the
library; pytest sends keys. No blind `t_getkey()`: draw something
recognisable first so pytest knows when to press.

pytest (`test_foo.py`):
- `run_com(name, check_begin=True)` runs to completion, returns `Rows` (lines
  between BEGIN and END; `.raw` 320 VRAM bytes, `.all` 8 rows, `.raw_row(r)`,
  `.box_extent(row, col)` bottom-right of the box at that top-left).
- `com`: `start`, `wait(text)`, `snap(rows=None, label=None)`, `key("enter"|
  "esc"|"down"|"up"|"left"|"right"|"space"|"backspace")`,
  `m.keys.type_line("text")`, `finish(name=None, check_begin=True)`. Each
  `com` verifies the DOS prompt is back (tries Esc/Enter, else aborts).
- `mame` (`mame.screen`, `.keys`, `.memory`); `smartcable` (host side of the
  device; skips without `-exp smartcable`).
- Box glyphs: `from pofotest.mame.screen import SINGLE, DOUBLE`.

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

def test_menu_pick(com):
    com.start("TMENU")
    com.wait("Three")
    com.key("down")
    com.key("enter")
    assert com.finish()[0] == "SEL 0 1"
```

Run one: `make -C tests/mame && make -C tests/mame test PYTEST_ARGS="-k hello"`.

### Smartcable tests (optional)

`test_smartcable.py` needs a MAME build with the smartcable device (TCP
127.0.0.1:9997); otherwise skipped.

    MAME=/path/to/mame make -C tests mame

### Debugging

- `POFOTEST_MODE=window make -C tests/mame test` shows the window (do not
  touch the keyboard); `POFOTEST_HOLD=1` keeps it open.
- `POFOTEST_MODE=attach POFOTEST_ATTACH=<run dir>` runs against a MAME
  started with `python -m pofotest start`.
- `PYTEST_ARGS="-x -k name"` selects tests; `POFOTEST_KEEP_RUN=1` keeps
  `<run>/nvram`. `final` in the artifacts is the screen after END.

### Environment

| variable | default | meaning |
| --- | --- | --- |
| `MAME` | `mame` | MAME binary (smartcable device enables `test_smartcable.py`) |
| `MAME_ROMPATH` | `~/.mame/roms` | ROM path (must contain `pofo/`) |
| `POFOTEST` | `../../../POFOTEST` | POFOTEST checkout (make variable) |
| `POFOTEST_MODE` | `headless` | `window` or `attach` |
| `POFOTEST_HOLD` | unset | `1`: keep the window open |
| `POFOTEST_ATTACH` | unset | run dir for `attach` |
| `POFOTEST_TIMEOUT` | `240` | session limit (s) |
| `POFOTEST_KEEP_RUN` | unset | `1`: keep `<run>/nvram` |
| `PYTEST_ARGS` | empty | extra pytest arguments |
| `BCC`, `AR86`, `LD86`, `NM86`, `SIZE86`, `LDLIBDIR` | tool defaults | toolchain overrides |

## 3. CI notes

- Link tests: package `dev86` only; `make -C tests`.
- MAME tests: `mame` (0.289-compatible), `mtools`, python3 `venv`, a POFOTEST
  checkout; `make -C tests/mame pofotest-venv` creates `tests/mame/.venv`.
- The `pofo` ROM set (`pofo/c101781-007.u3`, `c101782-007.u4`,
  `c101783-001a-01.u3`, `hd61830.bin`) is not in the repository: supply it
  privately and point `MAME_ROMPATH` at its parent. The `hd61830.bin`
  "NEEDS REDUMP" warning is expected.
- No NVRAM image needed. Typical job: `make -C tests && make -C tests/mame
  pofotest-venv && make -C tests mame`; keep `tests/mame/build/run/*` as
  artifacts.
