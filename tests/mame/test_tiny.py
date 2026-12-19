def test_tiny_fmt(run_com):
    text = run_com("TTINY")
    for want in ("U0=0 UMAX=65535", "DMIN=-32768", "X=AB", "IP=192.168.1.1"):
        assert want in text, f"{want!r} not in {list(text)}"
