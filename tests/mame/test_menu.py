import pytest

from vram import box_extent


@pytest.mark.parametrize("keys,expect", [
    (["enter"], "SEL 0 0"),
    (["down", "enter"], "SEL 0 1"),
    (["down", "down", "enter"], "SEL 0 2"),
    (["esc"], "ESC"),
])
def test_menu(com, keys, expect):
    com.start("TMENU")
    shown = com.snap(com.wait("Three"), "menu")
    # AH=10h computed bottom-right (BR line) matches what the ROM draws
    assert box_extent(shown, 1, 2) == (5, 10)
    for k in keys:
        com.key(k)
    rows = com.finish()
    assert rows[0] == expect, list(rows)
    assert rows[1] == "BR 5 10"


def test_menu_single_line_is_draw_only(com):
    """POFO_BOX_SINGLE: draws a single-line box and returns at once."""
    com.start("TMENUS")
    shown = com.snap(com.wait("RETURNED"), "single")   # printed after the call
    assert shown.raw_row(1)[2] == 0xDA                 # single-line top-left
    assert box_extent(shown, 1, 2) == (5, 10)
    com.key("enter")
    rows = com.finish()
    assert rows[0] == "DONE"
