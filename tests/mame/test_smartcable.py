"""smartcable against a host peer. Needs POFO_MAME_SMARTCABLE=<mame binary
with the smartcable expansion device>; skipped otherwise."""

import os
import threading

import pytest

from smartcable_peer import Peer

pytestmark = pytest.mark.skipif(
    not os.getenv("POFO_MAME_SMARTCABLE"),
    reason="set POFO_MAME_SMARTCABLE to a MAME build with the smartcable device")

REQ = bytes([0x50, 0x4F, 0x46, 0x4F, 0x00, 0xFF, 0x5A, 0xA5])


@pytest.fixture(scope="session")
def peer(mame_ctl):
    """One host connection for the whole MAME session."""
    p = Peer()
    p.watch_port_c()
    yield p
    p.close()


def run(com, ctl, peer, key, peer_fn=None, two_step=False):
    """Start the program, run peer_fn(peer) in a thread once READY, press
    `key`; returns (screen lines, peer_fn result)."""
    com.start("TSCABLE")
    com.wait("READY")
    result = {}
    thread = None
    if two_step:        # r/c: program opens, prints OPEN, waits for a key
        ctl.type_line(key)
        com.wait("OPEN")
        key = "g"
    peer.reset()
    if peer_fn:
        def target():
            try:
                result["v"] = peer_fn(peer)
            except Exception as e:  # reported via the assert below
                result["err"] = repr(e)
        thread = threading.Thread(target=target, daemon=True)
        thread.start()
    ctl.type_line(key)
    try:
        rows = com.finish("TSCABLE", check_begin=False, timeout=90.0)
    finally:
        if thread:
            peer.stop.set()
            thread.join(10)
            assert not thread.is_alive(), "peer thread did not stop"
        peer.reset()
    assert "err" not in result, result
    return list(rows), result.get("v")


def lines(rows):
    return [r.strip() for r in rows if r.strip()]


def test_send(com, mame_ctl, peer):
    rows, got = run(com, mame_ctl, peer, "s", lambda p: p.recv_block())
    assert got == REQ
    assert "S o=0 s=0 c=0" in lines(rows), rows


def test_receive(com, mame_ctl, peer):
    data = bytes(range(0x10, 0x1A))
    rows, ok = run(com, mame_ctl, peer, "r", lambda p: p.send_block(data), two_step=True)
    assert ok is True
    assert "R o=0 r=0 n=10 c=0" in lines(rows), rows
    assert "D " + data.hex().upper() in lines(rows), rows


def test_exchange(com, mame_ctl, peer):
    resp = bytes([0xDE, 0xAD, 0xBE, 0xEF, 0x01])

    def exchange(p):
        req = p.recv_block()
        return req, p.send_block(resp)
    rows, (req, ok) = run(com, mame_ctl, peer, "x", exchange)
    assert req == REQ and ok is True
    assert "X st=0 n=5" in lines(rows), rows
    assert "D " + resp.hex().upper() in lines(rows), rows


def test_receive_clamp(com, mame_ctl, peer):
    """Peer sends 10 bytes into a 4 byte buffer: the ROM rejects the block
    (status != 0) without writing past the buffer; the reported count is
    clamped to the buffer size."""
    data = bytes(range(0x21, 0x2B))
    rows, _ = run(com, mame_ctl, peer, "c", lambda p: p.send_block(data), two_step=True)
    ls = lines(rows)
    c = next(l for l in ls if l.startswith("C "))
    f = dict(kv.split("=") for kv in c.split()[1:])
    assert f["o"] == "0" and f["r"] != "0" and f["c"] == "0", c
    assert int(f["n"]) <= 4, c
    assert "G EEEEEEEEEEEEEEEE" in ls, rows


def test_no_peer(com, mame_ctl, peer):
    rows, _ = run(com, mame_ctl, peer, "n")
    print(lines(rows))
    assert "N o=0 s=6 c=0" in lines(rows), rows
