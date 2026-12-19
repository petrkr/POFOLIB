"""Host side of the smartcable expansion device (TCP 127.0.0.1:9997).

Wire protocol, 3-byte replies: {1,b} send byte to the Portfolio -> {0x81,ok,0};
{2,0} receive a byte from the Portfolio -> {0x82,ok,byte}; {3,1} watch Port C
-> {0x83,1,val} plus async {0x84,0,portC} events; {4,0} cancel -> {0x85,1,0}.

ROM framing (block = 0xA5, len lo, len hi, payload, checksum with
sum(len+payload+checksum) == 0 mod 256):
- Portfolio sends (AL=0): the Portfolio signals on Port C; the peer watches
  Port C, then sends 'Z' (sync), receives the block and returns the checksum
  as ACK.
- Portfolio receives (AL=1): the Portfolio emits 'Z', the peer sends the
  block and receives the checksum as ACK.
"""

import socket
import threading
import time

REQ_SEND, REQ_RECEIVE, REQ_WATCH, REQ_CANCEL = 1, 2, 3, 4
REP_SEND, REP_RECEIVE, REP_WATCH, EVT_PORT_C, REP_CANCEL = 0x81, 0x82, 0x83, 0x84, 0x85
BYTE_TIMEOUT = 0.5


def checksum(payload: bytes) -> int:
    return (-(len(payload) & 0xFF) - (len(payload) >> 8) - sum(payload)) & 0xFF


class Peer:
    def __init__(self, port=9997, connect_timeout=10.0):
        deadline = time.monotonic() + connect_timeout
        while True:
            try:
                self.sock = socket.create_connection(("127.0.0.1", port), timeout=1.0)
                break
            except OSError:
                if time.monotonic() > deadline:
                    raise
                time.sleep(0.1)
        self.buf = b""
        self.events = []
        self.stop = threading.Event()

    def reset(self):
        """Cancel any pending request and drop buffered replies/events, so
        the next exchange starts from a clean device state."""
        self.sock.sendall(bytes([REQ_CANCEL, 0]))
        self._reply(REP_CANCEL, BYTE_TIMEOUT)
        while self._msg(0.1) is not None:
            pass
        self.buf = b""
        self.events = []
        self.stop.clear()

    def close(self):
        try:
            self.reset()
        finally:
            self.sock.close()

    def _msg(self, timeout):
        deadline = time.monotonic() + timeout
        while len(self.buf) < 3:
            left = deadline - time.monotonic()
            if left <= 0:
                return None
            self.sock.settimeout(left)
            try:
                chunk = self.sock.recv(4096)
            except socket.timeout:
                return None
            if not chunk:
                raise ConnectionError("smartcable device closed the connection")
            self.buf += chunk
        m, self.buf = self.buf[:3], self.buf[3:]
        return m

    def _reply(self, reg, timeout):
        deadline = time.monotonic() + timeout
        while True:
            m = self._msg(max(deadline - time.monotonic(), 0))
            if m is None:
                return None
            if m[0] == EVT_PORT_C:
                self.events.append(m[2])
            elif m[0] == reg:
                return m

    def watch_port_c(self):
        self.sock.sendall(bytes([REQ_WATCH, 1]))
        assert self._reply(REP_WATCH, 2.0), "no Port C watch reply"

    def wait_port_c_event(self, timeout):
        """Port C value of the next change event, or None on timeout."""
        if self.events:
            return self.events.pop(0)
        deadline = time.monotonic() + timeout
        while not self.stop.is_set():
            m = self._msg(min(max(deadline - time.monotonic(), 0), 0.2))
            if m is not None and m[0] == EVT_PORT_C:
                return m[2]
            if time.monotonic() >= deadline:
                return None
        return None

    def _cancel(self):
        self.sock.sendall(bytes([REQ_CANCEL, 0]))
        self._reply(REP_CANCEL, BYTE_TIMEOUT)

    def send_byte(self, v):
        self.sock.sendall(bytes([REQ_SEND, v & 0xFF]))
        m = self._reply(REP_SEND, BYTE_TIMEOUT)
        if m is None:
            self._cancel()
            return False
        return m[1] == 1

    def recv_byte(self, timeout=BYTE_TIMEOUT):
        self.sock.sendall(bytes([REQ_RECEIVE, 0]))
        m = self._reply(REP_RECEIVE, timeout)
        if m is None:
            self._cancel()
            return None
        return m[2] if m[1] == 1 else None

    def recv_block(self, timeout=15.0):
        """Portfolio -> peer block. Returns the payload, or None."""
        if self.wait_port_c_event(timeout) is None:
            return None
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline and not self.stop.is_set():
            if not self.send_byte(ord("Z")):
                continue
            if self.recv_byte() != 0xA5:
                continue
            lo, hi = self.recv_byte(), self.recv_byte()
            if lo is None or hi is None:
                continue
            n = lo | (hi << 8)
            data = bytearray()
            for _ in range(n):
                b = self.recv_byte()
                if b is None:
                    break
                data.append(b)
            else:
                cs = self.recv_byte()
                if cs == checksum(bytes(data)):
                    self.send_byte(cs)          # ACK
                    return bytes(data)
        return None

    def send_block(self, payload: bytes, timeout=15.0):
        """Peer -> Portfolio block (waits for the Portfolio's 'Z'). Returns
        True if the Portfolio ACKed the checksum."""
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline and not self.stop.is_set():
            # Keep a receive request pending so the Portfolio's single sync
            # attempt finds the device listening (it gives up after ~2 s).
            if self.recv_byte(3.0) != ord("Z"):
                continue
            n = len(payload)
            frame = bytes((0xA5, n & 0xFF, n >> 8)) + payload + bytes((checksum(payload),))
            if all(self.send_byte(b) for b in frame):
                return self.recv_byte() == checksum(payload)
        return False
