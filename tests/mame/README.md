# POFOLIB MAME tests

Test programs (`progs/*.c`) run in stock MAME (`pofo` driver) from an A: card
image on a clean NVRAM; pytest compares the 40x8 screen text. Full guide
(architecture, isolation, card/boot, writing tests, debugging, environment
variables, CI): [docs/TESTING.md](../../docs/TESTING.md).

## Quick start

Prerequisites: MAME with the `pofo` ROM set (`MAME_ROMPATH`, default
`~/.mame/roms`), bcc/dev86, mtools, python3.

    make -C tests/mame          # build progs + build/ccma_ram
    make -C tests/mame venv     # once: .venv with pytest
    make -C tests/mame test     # pytest; never rebuilds
    make -C tests mame          # all of the above (not part of `make -C tests`)

Every program is built and tested in both calling conventions (`DEF`, `CC`).
`CC` programs use `pofo_crt0` instead of bcc's DOS startup (see
`docs/TESTING.md`, Variants).

Results and artifacts: `build/run/<stamp>/` (`artifacts/<test>/`,
`console.log`). `~/.mame` is never touched.

## Smartcable tests (optional)

`test_smartcable.py` needs a MAME build with the smartcable expansion device
(TCP 127.0.0.1:9997). Set `POFO_MAME_SMARTCABLE=<path to that mame binary>`:
the session then runs that binary with `-exp smartcable` (everything else as
usual). Unset, the tests are skipped and the stock `MAME` is used.

    POFO_MAME_SMARTCABLE=/path/to/mame make -C tests mame
    POFO_MAME_SMARTCABLE=/path/to/mame PYTEST_ARGS="-k smartcable" make -C tests/mame test

`smartcable_peer.py` is the host side (block framing, Port C watching).

## Layout

- `harness/` generic MAME control (kept separable):
  `mamectl.py`, `lua/server.lua`, `lua/helpers.lua`
- `conftest.py`, `vram.py`, `test_*.py`, `progs/`, `Makefile`: POFOLIB-specific
