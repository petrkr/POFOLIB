def test_serial(run_com):
    """19h/1Ah (no serial peripheral in the test session: -1), 1Bh stores
    the serial/parallel ID bytes, 1Ch stores and returns a table entry;
    everything is restored."""
    rows = run_com("TSERIAL")
    assert rows[0] == "P -1", list(rows)
    assert rows[1] == "I -1", list(rows)
    assert rows[2] == "S 5A A5 1 1", list(rows)
    assert rows[3] == "E 768 5A 1 1", list(rows)
