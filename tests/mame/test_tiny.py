def test_tiny_fmt(run_com):
    text = run_com("TTINY")
    for want in ("U0=0 UMAX=65535", "DMIN=-32768", "X=AB", "IP=192.168.1.1"):
        assert want in text, f"{want!r} not in {list(text)}"


def test_tiny_edge_values(run_com):
    rows = run_com("TTINY2")
    assert rows[0] == "0 65535|0 1 -1 32767 -32768", list(rows)
    assert rows[1] == "X=00,0A,FF I=0.0.0.0,10.0.2.15", list(rows)
    assert rows[2] == "I=255.255.255.255 S=[][ab] T=a7-b%c", list(rows)
    assert rows[3] == "D=0,9,10,65535 H=00,0F,F0,FF", list(rows)
