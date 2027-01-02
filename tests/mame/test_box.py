from pofotest.mame.screen import DOUBLE, SINGLE


def check_box(screen, top, left, bottom, right, style):
    tl, tr, bl, br, h, v = style
    raw = screen.raw_row
    assert raw(top)[left] == tl and raw(top)[right] == tr
    assert raw(bottom)[left] == bl and raw(bottom)[right] == br
    for c in range(left + 1, right):
        assert raw(top)[c] == h and raw(bottom)[c] == h
    for r in range(top + 1, bottom):
        assert raw(r)[left] == v and raw(r)[right] == v


def test_boxes(run_com):
    rows = run_com("TBOX")
    check_box(rows, 1, 0, 4, 9, SINGLE)     # pofo_box_draw
    check_box(rows, 1, 15, 4, 24, DOUBLE)   # pofo_box_draw_ex(..., DOUBLE, 0)
