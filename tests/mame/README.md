# POFOLIB MAME tests

Programs in `progs/*.c` run in stock MAME (`pofo` driver) from an A: card
image on clean NVRAM; pytest compares the 40x8 screen text. Full guide:
[docs/TESTING.md](../../docs/TESTING.md).

Needs MAME with the `pofo` ROM set (`MAME_ROMPATH`, default `~/.mame/roms`),
bcc/dev86, mtools, python3, a POFOTEST checkout (`POFOTEST ?=
../../../POFOTEST`).

    make -C tests/mame                 # build progs + build/ccma_ram
    make -C tests/mame pofotest-venv   # once: .venv with pytest + pofotest
    make -C tests/mame test            # pytest; never rebuilds
    make -C tests mame                 # build + test

Each program is built and tested in both calling conventions (`DEF`, `CC`).
Results: `build/run/<stamp>/`. `~/.mame` is never touched.

Smartcable tests (`test_smartcable.py`) need a MAME build with the smartcable
device (TCP 127.0.0.1:9997), else they are skipped:
`MAME=/path/to/mame make -C tests mame`.

Layout: `conftest.py` (POFOTEST plugin, `DEF`/`CC` variants), `pytest.ini`,
`test_*.py`, `progs/`, `Makefile`.
