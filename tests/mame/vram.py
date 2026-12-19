"""Helpers for reading box-drawing characters out of raw 40x8 VRAM rows."""

# CP437-style codes used by the ROM: (top-left, top-right, bottom-left,
# bottom-right, horizontal, vertical)
SINGLE = (0xDA, 0xBF, 0xC0, 0xD9, 0xC4, 0xB3)
DOUBLE = (0xC9, 0xBB, 0xC8, 0xBC, 0xCD, 0xBA)


def box_extent(screen, row, col):
    """Bottom-right (row, col) of the box whose top-left corner is at
    (row, col), following the top and left edges; None if no box there."""
    for style in (SINGLE, DOUBLE):
        tl, tr, bl, br, h, v = style
        if screen.raw_row(row)[col] != tl:
            continue
        c = col + 1
        while c < 40 and screen.raw_row(row)[c] != tr:
            c += 1
        if c >= 40:
            return None
        r = row + 1
        while r < 8 and screen.raw_row(r)[col] == v:
            r += 1
        if r < 8 and screen.raw_row(r)[col] == bl and screen.raw_row(r)[c] == br:
            return (r, c)
    return None
