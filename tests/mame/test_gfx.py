import re
from pathlib import Path

from pofotest.mame.graphics import compare, decode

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


def check(bm, region, expected):
    d = compare(bm, expected, region)
    assert d is None, f"region {region}:\n{d}"


def lib_version():
    """(major, minor, patch) parsed from include/pofo.h."""
    h = (Path(__file__).resolve().parents[2] / "include" / "pofo.h").read_text()
    return tuple(int(re.search(rf"#define POFO_VERSION_{n} (\d+)", h).group(1))
                 for n in ("MAJOR", "MINOR", "PATCH"))


def test_gfx(com):
    """Picture on the LCD after the direct flush (target 0) and after the
    diff flush (target 0x0780); the front copy at B000:0000 equals the LCD
    after the diff flush. Then text mode is restored (screen cleared:
    check_begin=False). Font: valid PFF1 accepted (0), bad magic rejected
    (1), text_w = 4 cells * 8, line pitch 5. Built-in fonts
    pofo_gfx_f6x9 / pofo_gfx_f4x6: rc 0, pitch 9 / 6, text_w of 4 chars
    24 / 16."""
    m = com.m
    com.start("TGFX")
    m.wait_idle()
    lcd = m.screen.lcd_graphics()
    check(lcd, (0, 0, 44, 5), A_PIC)          # fill, rect, XOR, pixel
    check(lcd, (0, 5, 240, 59), "." * 240 + ("\n" + "." * 240) * 58)
    com.key("enter")
    m.wait_idle()
    lcd = m.screen.lcd_graphics()
    check(lcd, (0, 0, 44, 5), A_PIC)          # unchanged bytes kept
    check(lcd, (0, 10, 8, 2), "#.#.#.#.\n.#.#.#.#")   # pattern fill
    check(lcd, (50, 10, 24, 4), TEXT)
    check(lcd, (100, 10, 4, 4), "####\n#..#\n#..#\n####")
    check(lcd, (0, 30, 3, 4), "##.\n.#.\n.#.\n##.")    # masked, clipped left
    assert lcd.pixel(239, 20) and lcd.pixel(0, 21)     # span across a row end
    assert not lcd.pixel(238, 20) and not lcd.pixel(1, 21)
    front = decode(m.memory.read_seg(0xB000, 0, 1920), msb_left=True)
    assert front == lcd, compare(lcd, front)
    com.key("enter")
    rows = com.finish(check_begin=False)
    row = next(r for r in rows if r.startswith("GFX "))
    assert row.split()[1:5] == ["0", "1", "32", "5"], row
    assert row.split()[6:12] == ["0", "9", "24", "0", "6", "16"], row
    if com.variant == "CC":
        # pofo_crt0 puts pofo__sig at DS:0: 'P' + library version.
        sig = m.memory.read_seg(int(row.split()[5]), 0, 4)
        assert bytes(sig) == b"P" + bytes(lib_version()), sig
