import pytest

from vram import box_extent

RESULT = {}   # per variant


def test_dialogs(com, variant):
    """Geometry of what the ROM actually draws; pofo_dialog_extent is
    compared in test_dialog_extent."""
    com.start("TDIALOG")
    s1 = com.snap(com.wait("Hello"), "message")
    com.key("enter")
    s2 = com.snap(com.wait("Oops"), "error")
    com.key("enter")
    s3 = com.snap(com.wait("Ttl3"), "multiline")
    com.key("enter")
    s4 = com.snap(com.wait("LONGER"), "three_lines")
    com.key("enter")
    rows = com.finish()
    # drawn boxes: title sits inside the top border, so a one-line message
    # is 3 rows tall
    assert box_extent(s1, 1, 2) == (3, 10)
    assert box_extent(s2, 1, 2) == (3, 9)
    assert box_extent(s3, 1, 14) == (4, 21)     # two body lines
    # error dialog erased itself once the key was pressed (s3 shows
    # only the multiline box at col 14)
    assert box_extent(s4, 1, 2) == (5, 18)      # 3 lines, long 2nd line
    assert box_extent(s3, 1, 2) is None
    assert all(s3.raw_row(r)[2:12] == b" " * 10 for r in (1, 2, 3))
    ext = [tuple(int(x) for x in r.split()[1:]) for r in rows if r.startswith("E")]
    RESULT[variant] = dict(ext=ext, drawn=[(3, 10), (3, 9), (4, 21), (5, 18)])


@pytest.mark.parametrize("i", [0, 1, 2, 3], ids=["message", "error", "multiline", "three_lines"])
def test_dialog_extent(i, variant):
    if variant not in RESULT:
        pytest.skip("test_dialogs did not run")
    assert RESULT[variant]["ext"][i] == RESULT[variant]["drawn"][i]
