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
and compares what appears on the 40x8 text screen (HD61830 VRAM). It covers
what only the ROM can tell: INT 60h/61h behaviour, drawn geometry, register
preservation (default and `-C-c -C-f` builds), blocking calls driven with key
presses. See the table in `tests/mame/README.md` for the current programs.

## 2. MAME harness architecture

```
 pytest (tests/mame)                         one MAME per pytest session
 +----------------------+
 | test_*.py            |
 |  com / run_com       |
 |  Com (conftest.py)   |
 |   |                  |
 |  MameCtl             |  writes  <run>/cmd/cmd_N.lua   (tmp + rename)
 |  harness/mamectl.py  | ------------------------------+
 |   ^                  |                               v
 |   | reader thread    |            +----------------------------------+
 |   |                  |            | MAME  -autoboot_script server.lua|
 |   +-- stdout lines --+<-----------|  periodic callback runs cmd_N    |
 |      (marker per cmd)|   print()  |  -> helpers.lua (h.*)            |
 +----------------------+            |  -> emulated Portfolio + A: card |
        |                            +----------------------------------+
        +--> <run>/console.log (raw dialogue, timestamps)
```

- `MameCtl.send_lua(code)` writes `code` plus `print("MAMECTL_DONE:<uuid>")`
  into the next numbered file and blocks until that marker line arrives on
  MAME's stdout. Anything slow inside the chunk (`emu.wait`, key taps, a
  natkeyboard post that is polled until drained) therefore completes before
  the call returns. `send_lua_result(expr)` prints a value first and returns
  the last line before the marker.
- `harness/lua/server.lua` (`-autoboot_script`) polls `$MAMECTL_DIR` from
  `emu.register_periodic`, runs `cmd_1.lua`, `cmd_2.lua`, ... strictly in order,
  once each (the file is removed before it runs). Chunks see the helpers as
  global `h`. `emu.wait` works inside chunks.
- `harness/lua/helpers.lua`: key lookup/tap, `type_line` (natkeyboard),
  `dump_memory`, `dump_vram`, `screenshot`, `watchdog`, `soft_reboot`,
  `shutdown`.
- The harness is fully dynamic: a test sends a command, reads the screen,
  decides, sends the next (wait for text, press a key, ...). Nothing is
  scripted in advance.

### Why not `-console` / FIFOs

Driving `mame -console` over stdin/FIFOs is not reliable: MAME's console plugin intermittently loses a command. The console
echoes the line, then logs

```
[LUA ERROR] in thread: return value must be string
```

and never runs it (sometimes it re-runs the previous command instead). The
caller then waits for a marker that never comes, which showed up as random
`MAME did not finish running: 'h.dump_vram(320)'` timeouts, reproducibly
under host CPU load. `console.log` of the failing runs contains exactly this
sequence. The plugin is MAME's code, so the harness avoids it.

### Why files and not a FIFO inside Lua

Lua's `io.read` has no non-blocking mode. A blocking read in the periodic
callback would stall the whole emulation until the next command arrives, so
key taps and `emu.wait` timing would freeze. Polling for the existence of a
file is non-blocking; the atomic rename guarantees MAME never reads a partial
command. Replies go the other way on stdout, which the reader thread consumes
independently.

## 3. Run isolation

Each pytest session creates `tests/mame/build/run/<YYYYmmdd-HHMMSS>-<pid>/`:

```
nvram/pofo/ccma_ram   copy of the A: card image (only this; no system NVRAM
                      -> clean first boot every session)
cfg/pofo.cfg          generated, see warning screen below
ini/ui.ini            generated: skip_warnings 1
snap/ diff/ state/ inp/ comments/   MAME's other writable dirs
cmd/                  cmd_N.lua command files
artifacts/<test>/     screenshots, screen text, raw VRAM per test
console.log           raw MAME stdout + every command sent, with timestamps
```

MAME is started with `-nvram_directory`, `-cfg_directory`,
`-snapshot_directory`, `-diff_directory`, `-state_directory`,
`-input_directory`, `-comment_directory` and `-inipath` all pointing into that
dir, so nothing under `~/.mame` is read or written (the ROM path is passed
explicitly: `MAME_ROMPATH`). At teardown `<run>/nvram` is deleted
(`KEEP_RUN=1` keeps it); artifacts and logs stay. `build/run/` is never
cleaned automatically.

**Warning screen.** MAME shows an "imperfect emulation / ROM needs redump"
screen on start that waits for a key. `-skip_gameinfo` handles the game info
screen; the warnings screen is skipped by `skip_warnings 1` (a UI option, only
accepted in `ui.ini`, not on the command line) **and** only if MAME recorded
the warning as acknowledged before. That record is `<ui_warnings launched=
warned=>` in `<cfg>/pofo.cfg` and must also list the machine's
imperfect/unemulated features, otherwise MAME shows the screen again. The
harness writes `pofo.cfg` with both timestamps = now and `<feature
device="pofo" type=... status=.../>` children parsed from `mame -listxml pofo`
(fallback: graphics/imperfect).

**Headless.** The default is `-video none`; screenshots still work. MAME prints
"-video none doesn't make much sense without -seconds_to_run"; ignore it.
`-seconds_to_run` is not used (the MAME developers consider its behaviour
final): a Lua watchdog (`h.watchdog(MAME_TIMEOUT)`, wall clock, exits MAME from
a frame callback) plus a pytest-side `proc.kill()` after `MAME_TIMEOUT + 30`
seconds bound a hung run. Emulation runs `-nothrottle` unless
`MAME_THROTTLE=1`.

## 4. Card and boot

- `make -C tests/mame` builds `build/ccma_ram`: a 128 KiB FAT12 image made
  with `mformat` + `mcopy`, same size and geometry as the Portfolio's own card
  (512 B sectors, 1 sector/cluster, 128 root entries, 8 sectors/track, 2 heads,
  16 tracks). It is attached with `-ccma ram`. mtools writes 2 FATs and media
  byte F0 where the real card has 1 FAT and FF; DOS reads it fine.
- `AUTOEXEC.BAT` (generated): `@ECHO OFF`, `ECHO POFOTEST <id>`. With a card
  that has an AUTOEXEC.BAT, the clean-NVRAM boot goes BIOS screen -> language
  prompt -> AUTOEXEC -> `a>`, **with no date/time prompts**. `<id>` is the
  first 8 hex digits of the sha1 of all `.COM` files, also written to
  `build/card_id`. `MameCtl.run_initial()` presses Enter at the BIOS screen,
  `e` at the language screen, then waits for `POFOTEST <id>` and the `a>`
  prompt and fails with a clear message if the id does not match (stale card
  image after a rebuild you did not copy, wrong `CARD_IMG`).
- `RUN.BAT` (generated): `CLS`, `ECHO BEGIN %1`, `%1`, `ECHO END %1`. Tests run
  programs as `A:RUN <NAME>`; plain `RUN` is a DIP DOS built-in and answers
  "File not found" (`CALL` is not supported either).
- Names: `progs/t_foo.c` becomes `TFOO.COM` (underscores removed and
  uppercased) because natkeyboard cannot type `_`. DOS 8.3 applies. Programs
  Every program is built twice (see Variants below): `<NAME>.COM` and
  `<NAME>C.COM`.
- **Screen budget**: 40x8. BEGIN is row 0; after END DOS prints a blank row
  and the `a>` prompt. To avoid scrolling BEGIN away a program may use at most
  **4 output rows** (rows 1..4, END lands on row 5). Programs that clear the
  screen or need more rows use `run_com(name, check_begin=False)`.
- Interactive programs (dialogs, menus, line edit) draw over rows 1..6: they
  save that area first (`T_AREA_TL/BR/SIZE` in `t_util.h`), restore it when
  done and print their results at row 1.

## 5. Writing a test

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
not guarantee.
The `variant` fixture (`DEF`/`CC`) is requested by `com`/`run_com`, so every
test using them runs for both builds (test ids end in `[DEF]`/`[CC]`) with the
same expectations; `Com.start("TFOO")` takes the base name and runs the
variant's file. A failure in only one variant points at a library bug in that
calling convention. To get a test for both conventions you only write it once.
If a test needs state shared between its variants (see `test_dialog.py`) key it
by `variant`. Both variants live on one card; usage is in the build output of
`mdir -i tests/mame/build/ccma_ram ::` (128 KiB capacity, about 26 KB used with
the current 9 programs x 2).

**pytest side** (`tests/mame/test_foo.py`), fixtures from `conftest.py`:

- `run_com(name, check_begin=True)` runs a program to completion and returns
  the rows between BEGIN and END as `Rows` (list of str; `.raw` = 320 raw VRAM
  bytes, `.all` = all 8 text rows, `.raw_row(r)` = 40 raw bytes of row r).
- `com` for interactive programs: `start(name)`, `wait(text)` (poll until text
  is on screen; asserts on timeout), `snap(rows=None, label=None)` (screenshot +
  screen text + raw VRAM into the artifacts dir), `key("enter"|"esc"|"down"|
  "up"|"left"|"right"|"space"|"backspace")`, `ctl.type_line("text")` (typed text
  followed by Enter), `finish(name=None, check_begin=True)`.
- `vram.py`: `box_extent(screen, row, col)` finds a box's bottom-right from its
  top-left corner; `SINGLE`/`DOUBLE` are the glyph codes (top-left, top-right,
  bottom-left, bottom-right, horizontal, vertical).
- Each `Com` start verifies the DOS prompt is back (a failed test may leave a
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

## 6. Debugging

- `MAME_WINDOW=1 make -C tests/mame test` shows the emulator window (do not
  touch the keyboard while it runs: real input reaches the emulated machine).
  Combine with `MAME_THROTTLE=1` for real-speed emulation.
- `PYTEST_ARGS="-x -k name"` selects tests. `KEEP_RUN=1` keeps `<run>/nvram`.
- Artifacts: `build/run/<latest>/artifacts/<test>/` has `screenshot_N.png`,
  `<label>.txt` (screen text), `vram_N.bin` (raw 320 bytes). `final.txt` is the
  screen after END. A failing assert message prints the rows.
- `build/run/<latest>/console.log`: `>` = command written, `<` = line read from
  MAME, monotonic timestamps. A command with no matching `MAMECTL_DONE` marker
  is the one that hung. Lua errors appear as `error: ...` lines.
- Manual commands: a session started with a debugger or paused test (e.g.
  `PYTEST_ARGS="--pdb"`) can be poked by writing a file into `<run>/cmd/`. The
  file name must be `cmd_N.lua` with N = the **next** number: the server runs
  `cmd_1`, `cmd_2`, ... in order and ignores everything else, so N = (number of
  `>` lines in `console.log`) + 1. Write it as a temp file and `mv` it into
  place. Example (dump the screen, output appears on MAME's stdout, i.e. in
  `console.log`): `print(h.dump_vram(320))`. An out-of-sequence name is simply
  never run.

## 7. Environment variables

| variable | default | meaning |
| --- | --- | --- |
| `MAME` | `mame` | MAME binary |
| `MAME_ROMPATH` | `~/.mame/roms` | ROM path (must contain `pofo/`) |
| `POFO_MAME_SMARTCABLE` | unset | path to a MAME build with the smartcable expansion device; runs the session with it and `-exp smartcable`, enabling `test_smartcable.py` (skipped when unset) |
| `MAME_WINDOW` | unset | `1`: `-window` instead of `-video none` |
| `MAME_THROTTLE` | unset | `1`: real speed instead of `-nothrottle` |
| `MAME_TIMEOUT` | `240` | Lua watchdog seconds; pytest kills MAME 30 s later |
| `CARD_IMG` | `tests/mame/build/ccma_ram` | card image copied into the run dir |
| `CARD_ID_FILE` | `tests/mame/build/card_id` | expected card id |
| `BOOT_SETTLE` | `1.0` | emulated seconds waited after MAME starts |
| `KEEP_RUN` | `0` | `1`: keep `<run>/nvram` after the session |
| `PYTEST_ARGS` | empty | extra pytest arguments for `make test` |
| `BCC`, `AR86`, `LD86`, `NM86`, `SIZE86`, `LDLIBDIR` | tool defaults | toolchain overrides for the link tests and `pofo.mk` |

## 8. CI notes

- Link tests: package `dev86` (bcc, as86, ld86, ar86, nm86, size86). No other
  dependency; run `make -C tests`.
- MAME tests: `mame` (0.289-compatible; `-listxml`, Lua autoboot, `-ccma` slot
  option), `mtools`, python3 with `venv` (`make -C tests/mame venv` installs
  pytest into `tests/mame/.venv`; never install pip packages system-wide).
- The `pofo` ROM set (`pofo/c101781-007.u3`, `c101782-007.u4`,
  `c101783-001a-01.u3`, `hd61830.bin`) is not in the repository and must come
  from a private source (CI secret / private artifact repository); point
  `MAME_ROMPATH` at its parent directory. The `hd61830.bin` "NEEDS REDUMP"
  warning is expected and suppressed.
- No NVRAM image is needed: every run boots clean from the generated card.
- Typical job: `make -C tests && make -C tests/mame venv && make -C tests mame`.
  A MAME session takes a few seconds (about 4 s for the full suite
  unthrottled); `MAME_TIMEOUT` bounds a hang. Keep
  `tests/mame/build/run/*/artifacts` and `console.log` as job artifacts.
