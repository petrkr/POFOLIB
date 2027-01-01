def test_disk(run_com):
    """08h size of C:, out-of-range 09h sizes return the maximum (and do
    not format), 0Bh on A: (card), B: (none) and drive 2 (C:, readable)."""
    rows = run_com("TDISK")
    s = rows[0].split()
    assert s[0] == "S" and int(s[1]) >= 8 and s[2] == s[3], list(rows)
    assert int(s[2]) > int(s[1]) and int(s[2]) % 8 == 0, list(rows)
    assert rows[1] == "V 1 0 1", list(rows)
