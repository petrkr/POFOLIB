# SPDX-License-Identifier: MIT
"""Graphics reference tests: drawing against per-pixel references (TGREF),
video RAM layout and ROM refresh (TVRAM), flush variants (TFLUSH)."""

import re

from pofotest.mame.graphics import compare, decode

VRAM_SEG = 0xB000
VRAM_LEN = 1920
BACK_OFF = 0x780

DARK = "\n".join(["#" * 240] * 64)
BLANK = "\n".join(["." * 240] * 64)


def front(m):
    """The front copy at B000:0000 as a Bitmap."""
    return decode(m.memory.read_seg(VRAM_SEG, 0, VRAM_LEN), msb_left=True)


def bit_reverse(data):
    return bytes(int(f"{b:08b}"[::-1], 2) for b in data)


def test_gfx_ref(com):
    """Table, clip and per-pixel reference checks of fill / hline / vline /
    rect / pixel / text / bitmap in CLR, SET, XOR, PAT, COPY and an
    invalid mode, for 10 clip rectangles, on the front copy and the back
    buffer (the program draws without entering graphics mode)."""
    rows = com.run("TGREF", check_begin=False, timeout=600)
    text = rows.text()
    com.ensure_prompt()
    print(text)
    refs = re.search(r"refs=(\d+)", text)
    ok = re.search(r"pass=(\d+) fail=(\d+)", text)
    assert refs and ok, f"no result lines:\n{text}"
    assert int(ok.group(2)) == 0, f"failures:\n{text}"
    assert int(ok.group(1)) == int(refs.group(1)) > 10000, text


def test_vram(com, artifacts):
    """The back buffer area is distinct from the front copy and the ROM
    refresh shows only 0000-077F on the LCD."""
    m = com.m
    com.start("TVRAM")
    dark = decode(bytes([0xFF] * VRAM_LEN), msb_left=True)

    def phase_c(b):
        # front copy all 0xFF, back area 0x00
        return b == dark and not any(m.memory.read_seg(VRAM_SEG, BACK_OFF, 0x1000 - BACK_OFF))

    m.screen.wait_graphics(phase_c, source=lambda: front(m))
    lcd = m.screen.lcd_graphics()
    lcd.save_png(artifacts.path("vram_before_refresh.png"))
    assert compare(lcd, BLANK) is None, "LCD not blank before the ROM refresh"
    com.key("enter")
    m.screen.wait_graphics(DARK)
    m.screen.lcd_graphics().save_png(artifacts.path("vram_after_refresh.png"))
    com.key("enter")
    rows = com.finish(check_begin=False, timeout=30)
    text = rows.text()
    com.ensure_prompt()
    print(text)
    assert "a bad lo=0 hi=0" in text, text
    assert "pass=1 fail=0" in text, text


def marker_ok(bm, v):
    """Variant v marks its image with a dark bar of 4 * (v + 1) pixels at
    (2, 61), light around it."""
    n = 4 * (v + 1)
    return (all(bm.pixel(2 + i, 61) for i in range(n))
            and not any(bm.pixel(x, 61) for x in (1, 2 + n, 3 + n, 4 + n, 5 + n)))


def test_flush(com, artifacts):
    """Every flush variant puts its image on the LCD: A, B, C, E and the
    diff flushes F1..F3 show the program's front copy; D (no bit reverse)
    shows it mirrored within each byte. Each variant's FLUSH_N flushes are
    timed in emulated time between two program-written marker writes
    (B000:0F00) around the loop; printed, not checked."""
    m = com.m
    com.start("TFLUSH")
    names = ["A", "B", "C", "D", "E", "F1", "F2", "F3"]

    def press_timed():
        with m.perf.measure(watch=[("program", 0xB0F00, 0xB0F00)], timeout=60) as r:
            m.keys.press("enter")
        assert r.end == "idle", r.end
        first, last, n = r.writes[0]
        assert n == 2, r.writes
        return last - first

    dur = {}
    for v in range(8):
        m.screen.wait_graphics(lambda b, v=v: marker_ok(b, v), source=lambda: front(m), timeout=120)
        dur[names[v]] = press_timed()

        def ready(lcd, v=v):
            raw = m.memory.read_seg(VRAM_SEG, 0, VRAM_LEN)
            fr = decode(raw, msb_left=True)
            want = decode(bit_reverse(raw), msb_left=True) if v == 3 else fr
            return marker_ok(fr, v) and any(raw) and lcd == want
        m.screen.wait_graphics(ready, timeout=120)
        m.screen.lcd_graphics().save_png(artifacts.path(f"flush_{names[v]}.png"))
        com.key("enter")
    rows = com.finish(check_begin=False, timeout=60)
    com.ensure_prompt()
    print("ms per 20 flushes: "
          + " ".join(f"{k}={d * 1000:.1f}" for k, d in dur.items()))
    assert all(d > 0 for d in dur.values()), dur
