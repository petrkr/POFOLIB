# DOS notes

The library does no DOS file I/O (`pofo_gfx_font` takes a font already in
memory); this concerns programs that load fonts or data.

## INT 21h AH=3Fh read past EOF (Portfolio ROM DOS)

Found in MAME with the real ROM.

- A read that **starts at or past EOF but inside the file's last allocated
  512-byte sector** ignores CX and returns/writes the rest of that sector
  (520-byte file: read at offset 520 returns 504 bytes, at 1023 returns 1).
  It overruns the caller's buffer and grows DOS's idea of the open file's
  size until the file is reopened.
- A read that starts before EOF and crosses it returns the correct count.

Safe use: never read at or after EOF. Get the size first (INT 21h AH=42h
AL=2) or read exact sizes. A "read until 0 bytes" loop overruns on its last
read.
