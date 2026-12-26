import pytest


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
    assert shown.box_extent(1, 2) == (5, 10)
    for k in keys:
        com.key(k)
    rows = com.finish()
    assert rows[0] == expect, list(rows)
    assert rows[1] == "BR 5 10"


def test_menu_single_line_is_draw_only(com):
    """pofo_menu_draw: draws a single-line box and returns at once."""
    com.start("TMENUS")
    shown = com.snap(com.wait("RETURNED"), "single")   # printed after the call
    assert shown.raw_row(1)[2] == 0xDA                 # single-line top-left
    assert shown.box_extent(1, 2) == (5, 10)
    com.key("enter")
    rows = com.finish()
    assert rows[0] == "DONE"


def test_menu_defaults(com):
    """Defaults text (ES:DI) is drawn right of the items, and AH=10h
    sizes the box for it."""
    com.start("TMENUD")
    shown = com.snap(com.wait("Maybe"), "defaults")
    assert "One" in shown[2] and "Yes" in shown[2], shown.text()
    assert "Three" in shown[4] and "Maybe" in shown[4], shown.text()
    extent = shown.box_extent(1, 2)
    com.key("down", "enter")
    rows = com.finish()
    assert rows[0] == "SEL 0 1", list(rows)
    assert rows[1] == "BR %u %u" % extent, list(rows)
