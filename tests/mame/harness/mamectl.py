"""Generic MAME harness for Atari Portfolio tests.

pytest starts MAME itself (one instance per session) and controls it via
the Lua command server (lua/server.lua).
"""

import os
import queue
import subprocess
import threading
import time
import uuid

HERE = os.path.dirname(os.path.abspath(__file__))
SERVER_LUA = os.path.join(HERE, "lua", "server.lua")


# Portfolio keyboard matrix fields (ioport tag, field name) for non-text keys.
KEYS = {
    "enter": (":keyboard:Y2", "Enter"),
    "esc": (":keyboard:Y7", "Esc"),
    "down": (":keyboard:Y4", "\u2193"),
    "up": (":keyboard:Y3", "\u2191"),
    "left": (":keyboard:Y5", "\u2190"),
    "right": (":keyboard:Y5", "\u2192"),
    "space": (":keyboard:Y6", "Space"),
    "backspace": (":keyboard:Y1", "Backspace"),
}


class Rows(list):
    """Screen text rows (list of str) plus .raw (bytes of the 40x8 VRAM)
    and .all (all 8 text rows) for tests that need absolute positions."""
    raw = b""
    all = ()

    def raw_row(self, r):
        return self.raw[r * 40:(r + 1) * 40]


class MameCtl:
    """Drives MAME through harness/lua/server.lua: Lua chunks in (files),
    completion marker out (stdout)."""

    def __init__(self, cmd_dir, stdout, timeout: float = 30.0, log_path=None):
        self._dir = cmd_dir
        self._seq = 0
        self._out = stdout
        self._timeout = timeout
        self._loaded_helpers = False
        self._lines: "queue.Queue[str]" = queue.Queue()
        self.log = []  # every line MAME printed, for diagnostics
        self._log_file = open(log_path, "w", buffering=1) if log_path else None
        threading.Thread(target=self._read_loop, daemon=True).start()

    def _read_loop(self) -> None:
        try:
            for line in self._out:
                line = line.rstrip("\n")
                self.log.append(line)
                if self._log_file:
                    self._log_file.write(f"{time.monotonic():.3f} < {line!r}\n")
                self._lines.put(line)
        except ValueError:
            pass

    def _write(self, text: str) -> None:
        """Queue a Lua chunk for harness/lua/server.lua (numbered file,
        written then renamed so MAME never sees a partial one)."""
        if self._log_file:
            self._log_file.write(f"{time.monotonic():.3f} > {text!r}\n")
        self._seq += 1
        tmp = os.path.join(self._dir, "tmp")
        with open(tmp, "w") as f:
            f.write(text)
        os.rename(tmp, os.path.join(self._dir, f"cmd_{self._seq}.lua"))

    def _wait_marker(self, marker: str, what: str, timeout=None):
        deadline = time.monotonic() + (timeout or self._timeout)
        result = None
        while time.monotonic() < deadline:
            try:
                line = self._lines.get(timeout=0.5)
            except queue.Empty:
                continue
            if line == marker:
                return result
            result = line
        raise TimeoutError(f"MAME did not finish running: {what!r}")

    def send_lua(self, code: str, timeout=None) -> None:
        marker = f"MAMECTL_DONE:{uuid.uuid4().hex}"
        self._write(code.rstrip("\n") + f' print("{marker}")\n')
        self._wait_marker(marker, code, timeout)

    def send_lua_result(self, expr: str, timeout=None) -> str:
        marker = f"MAMECTL_DONE:{uuid.uuid4().hex}"
        self._write(f'print({expr}) print("{marker}")\n')
        result = self._wait_marker(marker, expr, timeout)
        if result is None:
            raise TimeoutError(f"no result line before marker for: {expr!r}")
        return result

    def _helpers(self) -> None:
        if not self._loaded_helpers:
            self._loaded_helpers = True  # h is defined by server.lua

    def settle(self, seconds: float = 0.5) -> None:
        """Wait inside MAME (emulated time)."""
        self.send_lua(f"emu.wait({seconds})", timeout=self._timeout + seconds)

    def tap_key(self, tag: str, name: str) -> None:
        self._helpers()
        self.send_lua(f'h.tap(h.find_field("{tag}", "{name}"), 0.02, 0.3)')

    def run_initial(self, card_id: str, timeout: float = 20.0) -> None:
        """Clean-NVRAM boot, driven by what is on screen: copyright screen
        -> Enter, language -> "e"; the A: card's AUTOEXEC.BAT then prints
        "POFOTEST <card_id>" (no date/time prompts) and the "a>" prompt
        appears. Fails clearly if the card id differs (stale card)."""
        for needle, tag, key in (("BIOS:", ":keyboard:Y2", "Enter"),
                                 ("English", ":keyboard:Y2", "e  E")):
            rows = self.wait_text(needle, timeout)
            if not any(needle in r for r in rows):
                raise TimeoutError(f"init: {needle!r} never appeared: {rows}")
            self.tap_key(tag, key)
        # Read the id only once the prompt is up: the id line is complete
        # by then (reading it as soon as "POFOTEST" shows can catch it
        # half-printed).
        rows = self.wait_text("a>", timeout)
        if not any(r.startswith("a>") for r in rows):
            raise TimeoutError(f"init: no a> prompt: {rows}")
        ids = [r.split()[-1] for r in rows if r.startswith("POFOTEST ")]
        if not ids:
            raise TimeoutError(f"init: AUTOEXEC id line never appeared: {rows}")
        if ids[0] != card_id:
            raise RuntimeError(f"card id mismatch: screen {ids[0]!r}, "
                               f"build/card_id {card_id!r} (stale card image?)")

    def type_line(self, text: str) -> None:
        self._helpers()
        text = text.replace("\\", "\\\\").replace('"', '\\"')
        self.send_lua(f'h.type_line("{text}")')

    def soft_reboot(self) -> None:
        self.send_lua("h.soft_reboot()")

    def screenshot(self, path: str) -> None:
        self._helpers()
        self.send_lua(f'h.screenshot("{path}")')

    def dump_memory(self, tag: str, space: str, addr: int, length: int) -> bytes:
        self._helpers()
        return bytes.fromhex(
            self.send_lua_result(f'h.dump_memory("{tag}", "{space}", {addr}, {length})')
        )

    def dump_vram(self, length: int = 320, save_path=None) -> bytes:
        self._helpers()
        data = bytes.fromhex(self.send_lua_result(f"h.dump_vram({length})"))
        if save_path:
            with open(save_path, "wb") as f:
                f.write(data)
        return data

    def press(self, name: str) -> None:
        """Tap a key from KEYS (e.g. "down", "esc", "enter")."""
        tag, field = KEYS[name]
        self._helpers()
        self.send_lua(f'h.tap(h.find_field("{tag}", "{field}"), 0.05, 0.3)')

    def screen(self) -> Rows:
        data = self.dump_vram(320)
        rows = Rows("".join(chr(b) if 32 <= b < 127 else " "
                            for b in data[r * 40:(r + 1) * 40]) for r in range(8))
        rows.raw = data
        rows.all = tuple(rows)
        return rows

    def screen_text(self) -> list:
        """VRAM decoded as 8 rows of 40 characters (non-printables -> space)."""
        data = self.dump_vram(320)
        rows = []
        for r in range(8):
            chunk = data[r * 40:(r + 1) * 40]
            rows.append("".join(chr(b) if 32 <= b < 127 else " " for b in chunk))
        return rows

    def wait_text(self, needle: str, timeout: float = 10.0, step: float = 0.25) -> list:
        """Poll screen text (in emulated time) until `needle` appears."""
        waited = 0.0
        rows = self.screen()
        while not any(needle in r for r in rows) and waited < timeout:
            self.settle(step)
            waited += step
            rows = self.screen()
        return rows

    def watchdog(self, seconds: int) -> None:
        self._helpers()
        self.send_lua(f"h.watchdog({int(seconds)})")

    def shutdown(self) -> None:
        # MAME exits without printing a marker.
        try:
            self._write("h.shutdown()\n")
        except (OSError, ValueError, TimeoutError):
            pass

    def close(self) -> None:
        for f in (self._out,):
            try:
                f.close()
            except (OSError, ValueError):
                pass


def machine_features(mame, name="pofo"):
    """(type, status) of the root machine's <feature> elements."""
    import xml.etree.ElementTree as ET
    try:
        out = subprocess.run([mame, "-listxml", name], capture_output=True,
                             text=True, timeout=60, check=True).stdout
        root = ET.fromstring(out).find(f"machine[@name='{name}']")
        feats = [(f.get("type"), f.get("status")) for f in root.findall("feature")
                 if f.get("status") in ("imperfect", "unemulated")]
        if feats:
            return feats
    except Exception:
        pass
    return [("graphics", "imperfect")]


def build_mame_cmd(mame, rompath, run_dir, extra=()):
    d = {k: os.path.join(run_dir, k) for k in
         ("cfg", "snap", "diff", "state", "inp", "comments")}
    for p in d.values():
        os.makedirs(p, exist_ok=True)
    # Hermetic ini dir: ~/.mame/*.ini are not read. skip_warnings is a UI
    # option (ui.ini) and is not accepted on the command line.
    ini = os.path.join(run_dir, "ini")
    os.makedirs(ini, exist_ok=True)
    with open(os.path.join(ini, "ui.ini"), "w") as f:
        f.write("skip_warnings 1\n")
    # MAME only skips the bad-dump warning if it was acknowledged before,
    # recorded in <cfg>/pofo.cfg; fake that acknowledgement.
    # It must also list the machine's imperfect/unemulated features
    # (taken from -listxml; fallback: pofo graphics imperfect).
    now = int(time.time())
    feats = "".join(
        f'            <feature device="pofo" type="{t}" status="{st}" />\n'
        for t, st in machine_features(mame))
    with open(os.path.join(d["cfg"], "pofo.cfg"), "w") as f:
        f.write('<?xml version="1.0"?>\n<mameconfig version="10">\n'
                '    <system name="pofo">\n'
                f'        <ui_warnings launched="{now}" warned="{now}">\n'
                f'{feats}'
                '        </ui_warnings>\n'
                '    </system>\n</mameconfig>\n')
    cmd = [mame, "pofo", "-ccma", "ram", "-inipath", ini,
           "-nvram_directory", os.path.join(run_dir, "nvram"),
           "-cfg_directory", d["cfg"], "-snapshot_directory", d["snap"],
           "-diff_directory", d["diff"], "-state_directory", d["state"],
           "-input_directory", d["inp"], "-comment_directory", d["comments"],
           "-autoboot_script", SERVER_LUA, "-autoboot_delay", "0",
           "-skip_gameinfo", "-sound", "none"]
    # Headless by default (no window to steal focus / receive stray input);
    # MAME_WINDOW=1 for a visible window when debugging.
    cmd += ["-window"] if os.getenv("MAME_WINDOW") == "1" else ["-video", "none"]
    # Unthrottled by default; MAME_THROTTLE=1 runs at real speed.
    if os.getenv("MAME_THROTTLE") != "1":
        cmd.append("-nothrottle")
    if rompath:
        cmd += ["-rompath", rompath]
    return cmd + list(extra)


def start_mame(cmd, cmd_dir, cwd=None):
    """Start MAME; the Lua command server reads cmd_N.lua files from cmd_dir."""
    os.makedirs(cmd_dir, exist_ok=True)
    env = dict(os.environ, MAMECTL_DIR=cmd_dir)
    return subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, bufsize=1,
                            cwd=cwd, env=env)


class Artifacts:
    """Per-test screenshot/VRAM dumps under <run_dir>/artifacts/<name>/."""

    def __init__(self, ctl: MameCtl, base_dir: str, name: str):
        self._ctl = ctl
        self.dir = os.path.join(base_dir, "artifacts", name)
        os.makedirs(self.dir, exist_ok=True)
        self._shot = 0
        self._vram = 0

    def screenshot(self) -> None:
        self._shot += 1
        self._ctl.screenshot(os.path.join(self.dir, f"screenshot_{self._shot}.png"))

    def dump_vram(self) -> None:
        self._vram += 1
        self._ctl.dump_vram(save_path=os.path.join(self.dir, f"vram_{self._vram}.bin"))

    def save_vram(self, data: bytes) -> None:
        self._vram += 1
        with open(os.path.join(self.dir, f"vram_{self._vram}.bin"), "wb") as f:
            f.write(data)

    def save_text(self, rows, label="screen") -> None:
        with open(os.path.join(self.dir, f"{label}.txt"), "w") as f:
            f.write("\n".join(rows) + "\n")
