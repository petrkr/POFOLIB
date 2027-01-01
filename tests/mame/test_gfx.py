import re
from pathlib import Path

from pofotest.mame.graphics import decode

A_PIC = """
########....########....####....####....#...
########....#......#....####....####........
########....#......#....####....####........
########....#......#....####....####........
............########........................
"""

TEXT = """
####....###.....####....
#..#....#..#....#..#....
####....###.....####....
#..#....#..#....#..#....
"""

# (art, (x, y, w, h)): text COPY / PAT / COPY at x < 0 / invalid mode, fill
# COPY / invalid, bitmap SET / CLR / XOR / PAT / COPY+mask / SET+mask /
# invalid (pattern 0x55AA: even rows 0xAA, odd rows 0x55)
MODES = [
    ("#######....#####\n####..#....#####\n#######....#####\n####..#....#####",
     (0, 40, 16, 4)),
    ("###.#.######\n##.#########\n###.#.######\n##.#########", (0, 50, 12, 4)),
    ("....####\n....####\n....####\n....####", (0, 56, 8, 4)),
    ("####....\n#..#....\n####....\n#..#....", (160, 40, 8, 4)),
    ("########\n########\n########\n########", (200, 40, 8, 4)),
    ("########\n########\n########\n########", (210, 40, 8, 4)),
    ("####\n#..#\n#..#\n####", (100, 40, 4, 4)),
    ("....\n.##.\n.##.\n....", (108, 40, 4, 4)),
    ("....\n.##.\n#..#\n####", (116, 40, 4, 4)),
    ("#.#.\n...#\n#...\n.#.#", (124, 40, 4, 4)),
    ("####\n#.##\n#.##\n####", (132, 40, 4, 4)),
    ("##..\n#...\n#...\n##..", (140, 40, 4, 4)),
    ("####\n#..#\n#..#\n####", (148, 40, 4, 4)),
]


def lib_version():
    """(major, minor, patch) parsed from include/pofo.h."""
    h = (Path(__file__).resolve().parents[2] / "include" / "pofo.h").read_text()
    return tuple(int(re.search(rf"#define POFO_VERSION_{n} (\d+)", h).group(1))
                 for n in ("MAJOR", "MINOR", "PATCH"))


def test_gfx(com):
    """Picture on the LCD after the direct flush (target 0) and after the
    diff flush (POFO_GFX_BACK); the front copy at B000:0000 equals the LCD
    after the diff flush. Then text mode is restored (screen cleared:
    check_begin=False). Font: valid PFF1 accepted (0), bad magic rejected
    (1), text_w = 4 cells * 8, line pitch 5. Built-in fonts
    pofo_gfx_f6x9 / pofo_gfx_f4x6: rc 0, pitch 9 / 6, text_w of 4 chars
    24 / 16."""
    m = com.m
    com.start("TGFX")
    m.wait_idle()
    wait = m.screen.wait_graphics
    wait(A_PIC, region=(0, 0, 44, 5))          # fill, rect, XOR, pixel
    wait("." * 240 + ("\n" + "." * 240) * 58, region=(0, 5, 240, 59))
    com.key("enter")
    m.wait_idle()
    wait(A_PIC, region=(0, 0, 44, 5))          # unchanged bytes kept
    wait("#.#.#.#.\n.#.#.#.#", region=(0, 10, 8, 2))   # pattern fill
    wait(TEXT, region=(50, 10, 24, 4))
    wait("####\n#..#\n#..#\n####", region=(100, 10, 4, 4))
    wait("##.\n.#.\n.#.\n##.", region=(0, 30, 3, 4))  # masked, clipped left
    for art, reg in MODES:
        wait(art, region=reg)
    lcd = m.screen.lcd_graphics()
    assert lcd.pixel(239, 20) and lcd.pixel(0, 21)     # span across a row end
    assert not lcd.pixel(238, 20) and not lcd.pixel(1, 21)
    m.screen.wait_graphics(
        lcd, source=lambda: decode(m.memory.read_seg(0xB000, 0, 1920),
                                   msb_left=True))   # front copy == LCD
    com.key("enter")
    rows = com.finish(check_begin=False)
    row = next(r for r in rows if r.startswith("GFX "))
    assert row.split()[1:5] == ["0", "1", "32", "5"], row
    assert row.split()[6:12] == ["0", "9", "24", "0", "6", "16"], row
    if com.variant == "CC":
        # pofo_crt0 puts pofo__sig at DS:0: 'P' + library version.
        sig = m.memory.read_seg(int(row.split()[5]), 0, 4)
        assert bytes(sig) == b"P" + bytes(lib_version()), sig
