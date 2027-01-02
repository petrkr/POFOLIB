# INT 61h - ROM BIOS services (subset)

Source: Atari Portfolio Technical Reference Guide, Ed. 1 (1989), section 3
and 3.7. "Tested" = MAME with the real ROM. Unless noted, other registers
are preserved. "Wrapped" names the library function.

## Display modes

The text screen is a logical screen viewed through the 40x8 LCD:
- Normal (40x8): logical 40x8.
- Static PC (80x25): LCD is a window on 80x25, moved with Alt+cursor (1
  col/line), Fn+Alt+cursor (20 cols / 6 lines) or AH=11h.
- Tracked PC (80x25): like Static, the window follows the cursor.

Setup > Display: External Mode = start mode of an external program,
Internal Mode = DOS prompt.
- Tested: AH=0Eh get returns External Mode (01h at boot). Set changes only
  the active mode, not Setup, and does not outlive the program.
- If External != Internal and the program exits in a PC mode that differs
  from Internal, the ROM shows "Strike a key when ready ..." (observed in
  8 cases).

## 07h - Format CCM
- In: AL = drive (0 A:, 1 B:). Out: CF = 1 and AH = INT 13h error on failure.
- DESTROYS ALL DATA on the card. Drive >= 2 is refused with AH = 1 and CF
  clear (use 09h for C:). SI is clobbered.
- Tested: A: formatted while running from it, 0Bh valid afterwards; drive 2
  changes nothing; SI clobbered, DI/BP kept (own MAME instance, card copy).
- Wrapped: `pofo_disk_format` (0 or error; saves SI unless __CALLER_SAVES__).

## 08h - Get internal disk size
- Out: AX = disk segment, BX = size in Kbytes (variables 0040:0130 / 012E,
  set by 09h).
- Tested: 32 on fresh NVRAM, 64 after 09h. Wrapped: `pofo_disk_size` (BX).

## 09h - Format internal disk
- In: BX = new size of C: in Kbytes. Out: success reboots (INT 19h), never
  returns; failure BX = max size.
- BX rounds down to a multiple of 8; fails if < 8 or above max (RAM Kbytes,
  word 0040:0013, minus 2Ch). Tech Ref says CF = 1 on failure; the ROM clears
  it: only BX tells. All files on C: lost.
- Tested: 4 and 9999 return BX = 80; 64 formats and reboots (own MAME
  instance, fresh NVRAM). Wrapped: `pofo_disk_setsize`.

## 0Bh - CCM present and valid
- In: AL = drive. Out: CF = 0 if the boot sector can be read, else 1.
- Tech Ref says AH = INT 13h error; the ROM restores AX, so only CF. Drive
  is not checked (2 = internal disk).
- Tested: A: CF = 0, B: (empty) CF = 1, 2 CF = 0. Wrapped: `pofo_disk_valid`.

## 0Dh - Get screen size
- In: AH = 0Dh (guide's "AH 00H" is a misprint; AH=00h returns AX = 0).
- Out: AX = physical, DX = logical; high byte rows, low byte columns (counts).

| mode | AX | DX |
|------|----|----|
| Normal | 0828h (8x40) | 0828h |
| Static/Tracked PC | 0828h | 1950h (25x80) |
| Graphics | - | 1950h |

- Wrapped: `pofo_screen_size` (DX).

## 0Eh - Get/set screen mode
- In: AL = 0 get, 1 set with DL = mode. Out: DL = mode (get) / previous
  (set); DH kept.
- Modes: 00h 80x25 Static PC, 01h 40x8, 02h Tracked PC, 80h Graphics.
- To 40x8 with cursor/origin off the 40x8 area: origin reset to (0,0),
  screen cleared, cursor homed (the "only if off screen" condition untested).
- Tested: all four modes read back; Tracked -> 40x8 clears; 40x8 -> 80x25
  and 80x25 -> Tracked keep the text.
- Wrapped: `pofo_screen_mode` (POFO_QUERY = get).

## 0Fh - Get/set cursor mode
- In: AL = 0 get, 1 set with BL = mode (0 off, 1 underline, 2 block; other =
  off). AL = 2 (force) unused. Out: BL = mode / previous (always 0..2).
- Tested: initial mode 2. Wrapped: `pofo_screen_cursor` (other values
  rejected without a ROM call).

## 10h - Get/set virtual screen position
- In: AL = 0 get, 1 set with DH = row, DL = col of the window's top left.
- Out: DX = position before the call (get and set; guide says get only).
  Nothing validated; LCD redrawn only if the position changes. SI clobbered
  (0171h).
- Tested: 0,0 initially; set (3,5) returned 0,0. Wrapped: `pofo_screen_vpos`
  (restores SI).

## 11h - Move virtual screen
- In: AL = count (signed byte, keep < 128), DL = 1 up, 2 down, 3 left,
  4 right (0 or > 4: nothing). Static/Tracked PC only; like Alt+cursor.
  Clamped to 0..17 rows, 0..40 cols in 80x25; nothing moves in 40x8.
- Tested: (3,5) right 4 -> 3,9; down 2 -> 5,9; left 20 -> 5,0; up 1 -> 4,0;
  down 50 -> 17,0; right 100 -> 17,40. Wrapped: `pofo_screen_vmove`.

## 12h - Screen refresh
- In: AH = 12h. Copies VRAM to the LCD; all registers preserved.
- Wrapped: `pofo_screen_flush`.

## 15h - Sound
- In: AL = 0 key click, 1 beep, 2 alarm. Out: none. Can draw high current;
  the alarm times out after ~15 s.
- Tested: blocks until the sound ends (beep 250.9 ms). Wrapped:
  `pofo_sound_effect`.

## 16h - Melody tone
- In: CX = length in 10 ms, DL = PCD3311T 6-bit tone code. Out: none.
- Codes are not ordered by pitch (copied from the scanned guide page; the
  text extraction is garbled):

| code | note | Hz | code | note | Hz |
|---|---|---|---|---|---|
| 30h | D#5 | 622.3 | 3Ch | E6 | 1318.5 |
| 31h | E5 | 659.3 | 3Dh | F6 | 1396.9 |
| 32h | F5 | 698.5 | 0Eh | F#6 | 1480.0 |
| 33h | F#5 | 740.0 | 3Eh | G6 | 1568.0 |
| 34h | G5 | 784.0 | 2Ch | G#6 | 1661.2 |
| 35h | G#5 | 830.6 | 3Fh | A6 | 1760.0 |
| 36h | A5 | 880.0 | 04h | A#6 | 1864.7 |
| 37h | A#5 | 932.3 | 05h | B6 | 1975.5 |
| 38h | B5 | 987.8 | 25h | C7 | 2093.0 |
| 39h | C6 | 1046.5 | 2Fh | C#7 | 2217.5 |
| 3Ah | C#6 | 1108.7 | 06h | D7 | 2349.3 |
| 29h | D6 | 1174.7 | 07h | D#7 | 2489.0 |
| 3Bh | D#6 | 1244.5 |  |  |  |

- Tested: 100 x 10 ms blocks for 1001.4 ms; only code 30h played, the table
  is unverified. Wrapped: `pofo_sound_tone`.

## 17h - Dial number
- In: DS:SI = string, CX = length; chars 0-9 A-D * # (upper case). Out: none.
- Tested: "123" blocks 611.4 ms (default duration) until the last tone ends.
  Wrapped: `pofo_sound_dial` (counts the length).

## 18h - Sound settings
- In: AL = 0/1 mute, 2/3 key click, 4/5 bleep, 6/7 alarm, 8/9 DTMF duration;
  even = get, odd = set.
- AL 0..7: flags in bits 10h/20h/40h/80h of 0040:0126, bit set = OFF. Get:
  DL = 0 off / 1 on, DH untouched. Set: DL = 0 sets the bit, nonzero clears.
- AL 8/9: full DX = the word at 0040:019B, busy-wait loop count per DTMF tone
  (0 = 65536); boot default 72E3h (29411). The Tech Ref's DL on/off text is
  wrong for 8/9.
- Tested: boot 0/2/4/6 -> 1, 8 -> 29411; set/get round-trips; dial("123")
  611 ms default, 1361 ms with DX = 0.
- Wrapped: `pofo_sound_state` (POFO_QUERY = get; DX cleared before get).

## 19h - Get serial port parameters
- In: DX = port (ignored). Out: AH = 0, AL = params (baud code bits 7-5,
  parity 4-3, stop 2, word length 1-0: INT 14h Fn 0 format); AH = 80h if
  the port base in the BIOS data area is 0.
- ROM zeroes DX and calls INT 14h AH=FCh: always port 1.
- Tested: smartcable (no UART) AH = 80h; `-exp uart` (HPC-102) A3h.
  Wrapped: `pofo_serial_params` (-1 on error).

## 1Ah - Get peripheral ID
- Out: AH = ID, AL = FFh if a peripheral is installed (bit 20h of port 8051h);
  otherwise AX unchanged (Tech Ref says AL = 0). ID from port 807Fh; bit 7
  set reads as 80h.
- Tested: smartcable none; `-exp uart` ID 01h. Wrapped: `pofo_serial_id`
  (-1 if none; clears AX first).

## 1Bh - Set peripheral ID
- In: AL = 0 serial / 1 parallel, DL = ID. Out: none. Stored at 0040:0196
  (AL=0) / 0197 (AL=1) and compared with the attached peripheral's ID; other
  AL does nothing. No get service.
- Wrapped: `pofo_serial_setid`.

## 1Ch - Preset/return peripheral data
- In: AL = 0 preset, 1 return; BH = entry 4..9; preset: BL = value, DX = port.
  Out (return): BL = value, DX = port.
- Table at 0040:01A3, 3 bytes/entry (value, port word). Preset writes BL to
  port DX at once and again on every power-up (non-zero ports). Entries 0..3
  are rejected unless CX = 5858h. Invalid BH: nothing happens, no error.
  Release an entry by presetting port 0 (the ROM still writes to port 0).
- Tested: round-trip (port 0300h, value 5Ah); entry 9 restored.
- Wrapped: `pofo_serial_preset`, `pofo_serial_entry` (CX cleared, so 0..3 stay
  protected).

## 1Eh - Get/set clock tick speed
- In: AL = 0 get, 1 set with BX = 0 (tick every 128 s) or 1 (every second,
  more power). Out (get): BX = 0/1 (bit 04h of 0040:0125).
- Other BX on set is ignored (0FFFFh is a no-op); set returns nothing.
- Tested: 0 at boot; set 1 reads 1. Wrapped: `pofo_rom_tick_speed` (queries
  first, returns the previous value).

## 1Fh - Key/NMI screen refresh
- In: AL = 0 get, 1 set with DH = NMI refresh, DL = key refresh (0/1; a byte
  with bit 7 set or > 1 is left unchanged). Out (get): DX = DH (bit 08h) and
  DL (bit 10h of 0040:0125), each 0/1.
- Tech Ref says set returns the old state; the ROM returns nothing. AL = 2
  sets bit 01h of 0040:0127 (undocumented, not wrapped).
- Tested: 0/0 at boot; set 0101h reads 0101h. Wrapped:
  `pofo_rom_refresh_state` (queries first).

## 20h - INT 9h revectoring
- In: AL = 0 get, 1 set with DL = 0 disable / 1 enable. Out (get): DL = 0/1.
- The ROM revectors INT 9h to the BIOS (keyboard I/O is not IBM compatible),
  on by default; the function table says "partly supported".
- Tested: 1 at boot; while enabled the ROM restores the vector continuously;
  after disabling, an own INT 9 hook stays and gets every make/break.
- Wrapped: `pofo_rom_int9_revector`.

## 24h - ROM/CCM space state
- In: AL = 0 get, 1 set with DL = ROM state, DH = CCM state. Out: DL, DH =
  state before the call (set too); CF = 1 on an invalid value.
- Mapped at C000:0..DFFF:F: DL 0 internal apps ROM, 1 CCM A:, 2 CCM B:, 3
  expansion ROM; DH 0 CCM drives disabled, 1 A: / 2 B: permanently enabled.
  Read from port 8051h and flags 20h/40h/01h of 0040:0137.
- A set writes DL before checking DH, and DL > 3 clears bit 01h of 0040:0137
  before failing: an invalid set is not a no-op.
- Tested: 0 at boot; set 0101h reads 0101h. Wrapped: `pofo_rom_space`.

## 26h - Power control
- In: AL = 0 get, 1 set with DL = state. Out: DL = state before (set too).
- DL 0 power down on low battery, 1 prevent with warning, 2 prevent
  silently. Bits 02h/01h of 0040:0126: get returns 1 for 02h, 2 for 02h+01h
  (01h alone reads 0). Set 0 clears both, 1 sets 02h, 2 sets 01h, DL > 2
  changes nothing (0FFh = pure query).
- ROM quirk: 2 only takes effect on top of 1 (set 2 from 0 reads 0; set 1
  from 2 stays 2).
- Tested: sequence 0, 1, 2 reads back; wrapper's set 2 from 0 reads 2.
- Wrapped: `pofo_rom_power` (a set issues 0, 1, .., state in turn).

## 28h - Text/keyboard language
- In: AL = 0 get, 1 set with DH = text, DL = keyboard (byte with bit 7 set
  unchanged); AL = 3 returns ES:CX keyboard table, ES:DX language table
  (not wrapped). Out: DX = languages before the call (set too).
- Stored at 0040:012C (text) / 012D (keyboard). Tech Ref says 1..3; clean
  NVRAM gives 0; the ROM does not range check.
- Tested: 0 at boot; set 0203h reads 0203h. Wrapped: `pofo_rom_language`
  (POFO_QUERY sets bit 7 in both bytes: a no-op returning the old value).

## 2Ch - Get BIOS version
- Out: BX = offset of the string "1.072$" ('$'-terminated); DS overwritten
  with 0040h.
- Tech Ref says DS:BX; in this ROM the string is in segment E000h (0040:BX is
  RAM): use E000:BX. The caller's DS is clobbered.
- Tested: BX = 2EFEh, E000:2EFE = "1.072$". Wrapped: `pofo_rom_bios_version`
  (copies up to '$', restores DS).

## 2Dh - Turn system off
- Like typing OFF: ROM power-down routine saves registers and stack, returns
  after the next power-on.
- Tested: program stops for good, screen kept, no key wakes it (own MAME
  instance). Wrapped: `pofo_rom_off`.

## 2Eh - System status line
- In: AL = 0 disable, <> 0 enable; DH = row, DL = col on the logical screen.
  Out: none.
- DH/DL are used for disable too (guide says enable only): the line (38
  chars: date, time, lock keys) is drawn over VRAM and the covered text
  saved; disable restores it at DX, so pass the same one. Not in Graphics
  mode. Same as the LOCK key.
- Tested: at row 7 col 0 the line appears in columns 0..37, blank after
  disable, row 0 untouched. Wrapped: `pofo_screen_status_line`.
