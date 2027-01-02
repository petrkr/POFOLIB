# int 61h - Atari Portfolio ROM BIOS services (subset)

Source: Atari Portfolio Technical Reference Guide, Ed. 1 (Atari, 1989),
section 3 (Int 61H functions) and 3.7 (Screen Handling). Only the
functions below are documented here; each note says what was tested in
MAME.

## Display modes

The text screen is a logical screen viewed through the 40x8 LCD:

- Normal (40x8): logical screen 40x8, meant for software written for the
  Portfolio (command processor, built-in applications).
- Static PC (80x25): the LCD is a 40x8 window onto a logical 80x25
  screen, moved with Alt+cursor (1 column/line) or Fn+Alt+cursor (20
  columns / 6 lines), or INT 61h/AH=11h.
- Tracked PC (80x25): like Static, but the window follows the cursor.

Setup > Display has two settings (Owner's Manual, "External and Internal
Modes"): External Mode is the mode an external program (e.g. a .COM run
from a card) starts in, Internal Mode the one used at the DOS prompt.

Tested in MAME:
- AH=0Eh get returns the External Mode setting while a program runs
  (01h at boot with Normal/Normal).
- AH=0Eh set changes only the active mode, never the Setup settings, and
  does not outlive the program: the next program starts in External Mode
  again. A program does not have to restore the mode before exit.
- When External and Internal differ and the program exits in a PC mode,
  the ROM shows "Strike a key when ready ..." before returning to the
  prompt (so the output can be read with Alt+cursor). Observed rule
  (8 cases, not exhaustive): shown if External != Internal, the exit
  mode is a PC mode and it differs from Internal.

## INT 61h / 07h - Format Credit Card Memory (CCM)

Input: AH = 07h; AL = drive number, 0 = A:, 1 = B:.
Output: CF = 1 and AH = INT 13h error code on failure.

DESTROYS ALL DATA on the card. The ROM formats through INT 13h. A drive number
of 2 or more is refused without any effect, but with AH = 1 and CF
clear (the Tech Ref only says not to use it for the internal disk; use
09h). The handler changes SI.

Tested in MAME: A: formatted while the program runs from it; INT 61h/0Bh
reports the card valid afterwards and DIR A: finds no file (the
program's own batch file is gone); drive 2 changes nothing (C: size
unchanged); SI is clobbered, DI and BP survive. The test runs in a MAME
instance of its own on a copy of the test card.

Wrapped by pofo_disk_format(): returns 0 or the error code, saves SI
unless __CALLER_SAVES__.

## INT 61h / 08h - Get size of internal disk

Input: AH = 08h.
Output: AX = segment of the disk, BX = size in Kbytes.

As the Tech Ref says. Both values are variables at 0040:0130 (segment)
and 0040:012E (size), written by 09h. Other registers are unchanged.

Tested in MAME: BX = 32 on a fresh NVRAM and 64 after 09h formatted
64 K.

Wrapped by pofo_disk_size() (BX only, the segment is not exposed).

## INT 61h / 09h - Format internal disk

Input: AH = 09h; BX = new size of C: in Kbytes.
Output: on success the system reboots (INT 19h) and the call never
returns. On failure BX = the maximum possible size in Kbytes.

The ROM rounds BX down to a multiple of 8 and fails when it is below 8
or above the maximum, which is the RAM size in Kbytes (word 0040:0013)
less 2Ch. The Tech Ref says CF = 1 on failure; the ROM clears CF on
that path (the AND which rounds the maximum clears it), so only BX
tells. All files on C: are lost.

Tested in MAME: sizes 4 and 9999 return BX = 80 without any change; 64
formats C: and reboots, and 08h then reports 64. The format test runs in
a MAME instance of its own (fresh NVRAM).

Wrapped by pofo_disk_setsize().

## INT 61h / 0Bh - Determine if CCM present and valid

Input: AH = 0Bh; AL = drive number, 0 = A:, 1 = B:.
Output: CF = 0 if the boot sector of the drive can be read, else CF = 1.

The Tech Ref says AH returns the INT 13h error code on failure. The ROM
reads the first sector through INT 13h AH = 02h and then restores AX,
so AH is unchanged and only CF is returned. The drive number is not
checked; 2 reads the internal disk. Other registers are unchanged.

Tested in MAME: A: (test card) CF = 0, B: (empty slot) CF = 1, drive 2
CF = 0.

Wrapped by pofo_disk_valid() (1 = CF clear, 0 = CF set).

## INT 61h / 0Dh - Get screen size

Input: AH = 0Dh. (The guide's parameter line reads "AH 00H" - a misprint;
AH=00h returns AX=0 and does nothing, tested in MAME.)
Output: AX = physical screen size, DX = logical screen size; high byte =
rows, low byte = columns (counts, not maximum indices).

Tested in MAME (BX, CX, SI, DI, BP, DS, ES, SS unchanged):

| Mode       | AX (physical) | DX (logical) |
|------------|---------------|--------------|
| Normal     | 8x40 (0828h)  | 8x40 (0828h) |
| Static PC  | 8x40          | 25x80 (1950h)|
| Tracked PC | 8x40          | 25x80        |
| Graphics   | -             | 25x80        |

Wrapped by pofo_screen_size() (returns DX).

## INT 61h / 0Eh - Get/Set screen mode

Input: AH = 0Eh; AL = 0 get, AL = 1 set with DL = new mode.
Output: DL = mode (get) or previous mode (set); DH is kept.
Mode values (mutually exclusive): 00h 80x25 (Static PC), 01h 40x8
(Normal), 02h Tracked PC, 80h Graphics.
The guide: when changing to 40x8 with the cursor or the virtual screen
origin off the 40x8 area, the origin is reset to (0,0), the screen
cleared and the cursor homed.

Tested in MAME: get/set of 00h, 01h, 02h and 80h read back correctly and
return the previous mode; AX, BX, CX, SI, DI, BP, DS, ES, SS unchanged.
Tracked -> 40x8 cleared the screen and homed the cursor; 40x8 -> 80x25
and 80x25 -> Tracked kept the text. The "only if off screen" condition
was not tested.

Wrapped by pofo_screen_mode() (POFO_QUERY = get).

## INT 61h / 0Fh - Get/Set cursor mode

Input: AH = 0Fh; AL = 0 get, AL = 1 set with BL = new mode (0 off,
1 underline, 2 block; any other BL is treated as off). AL = 2 (force
mode, guide) is not used.
Output: BL = mode (get) or previous mode (set).
The ROM derives the mode from two flag bits, so BL is always 0..2.

Tested in MAME: the initial mode of a program is 2 (block); set and get
read back, set returns the previous mode.

Wrapped by pofo_screen_cursor() (POFO_QUERY = get; values other
than -1, 0..2 are rejected without calling the ROM).

## INT 61h / 10h - Get/Set virtual screen position

Input: AH = 10h; AL = 0 get, AL = 1 set with DH = row, DL = column of the
40x8 window's top left on the logical screen.
Output: DX = position before the call, for get and set alike (the guide
lists DX for AL=0 only). Nothing is validated; the LCD is redrawn only
when a set changes the position. BX is preserved, SI is clobbered (set to
0171h).

Tested in MAME: get returns 0,0 initially and follows AH=11h moves; set
(3,5) returned the old position 0,0 and read back as 3,5.

Wrapped by pofo_screen_vpos() (POFO_QUERY = get; the wrapper
restores SI).

## INT 61h / 11h - Move virtual screen

Input: AH = 11h; AL = number of lines/columns; DL = direction (1 up,
2 down, 3 left, 4 right; 0 or above 4 does nothing). Static or Tracked PC
mode only; same effect as Alt+cursor. The new position is clamped to
0..(logical - 40 columns / 8 rows), i.e. 0..17 rows, 0..40 columns in an
80x25 screen; in 40x8 mode nothing moves. AL is a signed byte (keep it
below 128).

Tested in MAME: from 3,5 right 4 -> 3,9, down 2 -> 5,9, left 20 ->
5,0 (clamped), up 1 -> 4,0, down 50 -> 17,0, right 100 -> 17,40; AX and
DX unchanged.

Wrapped by pofo_screen_vmove(direction, count).

## INT 61h / 12h - Screen refresh

Input: AH = 12h. No output; copies VRAM to the LCD. All registers
preserved.

Tested in MAME: the call returns with the registers unchanged (the
effect is not observable through the test API, VRAM is shown anyway).

Wrapped by pofo_screen_flush().

## INT 61h / 15h - Sound generation

Input: AH = 15h; AL = 0 key click, 1 beep, 2 alarm. No output. The guide
warns that sound can draw a high current and that the alarm times out
after about 15 seconds.

Tested in MAME: the call blocks until the sound ends (beep 250.9 ms of
emulated time).

Wrapped by pofo_sound_effect().

## INT 61h / 16h - Melody tone generator

Input: AH = 16h; CX = length in 10 ms units; DL = tone code (PCD3311T
6-bit codes, table below). No output.

| code | note | Hz |
|---|---|---|
| 30h | D#5 | 622.3 |
| 31h | E5 | 659.3 |
| 32h | F5 | 698.5 |
| 33h | F#5 | 740.0 |
| 34h | G5 | 784.0 |
| 35h | G#5 | 830.6 |
| 36h | A5 | 880.0 |
| 37h | A#5 | 932.3 |
| 38h | B5 | 987.8 |
| 39h | C6 | 1046.5 |
| 3Ah | C#6 | 1108.7 |
| 29h | D6 | 1174.7 |
| 3Bh | D#6 | 1244.5 |
| 3Ch | E6 | 1318.5 |
| 3Dh | F6 | 1396.9 |
| 0Eh | F#6 | 1480.0 |
| 3Eh | G6 | 1568.0 |
| 2Ch | G#6 | 1661.2 |
| 3Fh | A6 | 1760.0 |
| 04h | A#6 | 1864.7 |
| 05h | B6 | 1975.5 |
| 25h | C7 | 2093.0 |
| 2Fh | C#7 | 2217.5 |
| 06h | D7 | 2349.3 |
| 07h | D#7 | 2489.0 |

The codes are not ordered by pitch; they are copied from the scanned
guide page (checked against the page image, the text extraction of it
is garbled).

Tested in MAME: 100 x 10 ms blocks for 1001.4 ms. Only code 30h was
played; the table was not verified.

Wrapped by pofo_sound_tone().

## INT 61h / 17h - Dial number

Input: AH = 17h; DS:SI = string, CX = its length. Valid characters are
0-9 A-D * # (letters upper case). No output.

Tested in MAME: "123" blocks for 611.4 ms with the default DTMF
duration (see 18h), i.e. it blocks until the last tone ends.

Wrapped by pofo_sound_dial() (the length is counted by the wrapper).

## INT 61h / 18h - Sound settings

Input: AH = 18h; AL = 0/1 mute, 2/3 key click, 4/5 bleep, 6/7 alarm,
8/9 DTMF tone duration; even = get, odd = set.

AL = 0..7: on/off flags, bits 10h (mute), 20h (key click), 40h (bleep)
and 80h (alarm) of the byte at 0040:0126; a set bit means OFF. Get
returns DL = 0 (off) or 1 (on) and leaves DH untouched; set with
DL = 0 sets the bit (off), nonzero clears it (on).

AL = 8/9: the full 16-bit DX is read from / written to the word at
0040:019B. It is the busy-wait loop count per DTMF tone (`mov cx,[19Bh]`
/ `loop $` in the ROM); 0 means 65536 iterations. Boot default 72E3h
(29411).

The Tech Ref's DL 0/1 on/off description is wrong for AL = 8/9.

Tested in MAME: after boot 0/2/4/6 return 1 and 8 returns 29411. Set
followed by get returns the set value for all five. With the default
duration dial("123") takes 611 ms; DX = 0 takes 1361 ms.

Wrapped by pofo_sound_state() (POFO_QUERY (-1) = query only; what 0..4 = the five
pairs; DX is cleared before the get, so 0..3 return 0/1).

## INT 61h / 19h - Get serial port parameters

Input: AH = 19h; DX = port number (ignored).
Output: AH = 0 and AL = composite parameters, else AH = 80h.

The ROM zeroes DX and calls INT 14h with AH = FCh, so it always reads
serial port 1 and the Tech Ref's "DX = serial port number" has no effect.
AL = baud code (bits 7-5) | line control bits 4-0 (parity 4-3, stop bit
2, word length 1-0), the INT 14h Fn 0 format. AH = 80h when the port
base in the BIOS data area is 0 (no serial port). All registers are kept.

Tested in MAME: with the smartcable expansion (no UART) the call fails
(AH = 80h). With `-exp uart` (HPC-102) it returns A3h (baud code 5, 8N1).

Wrapped by pofo_serial_params() (-1 on error).

## INT 61h / 1Ah - Get peripheral ID byte

Input: AH = 1Ah.
Output: AH = ID byte, AL = FFh if a peripheral is installed (bit 20h of
port 8051h); otherwise AX is returned unchanged (the Tech Ref says
AL = 0).

The ID is read from port 807Fh; an ID with bit 7 set is returned as 80h.
No other register changes.

Tested in MAME: with the smartcable expansion no peripheral is detected;
with `-exp uart` the ID is 01h.

Wrapped by pofo_serial_id() (-1 if none; AX is cleared before the call).

## INT 61h / 1Bh - Set peripheral ID byte

Input: AH = 1Bh; AL = 0 serial, 1 parallel; DL = peripheral ID.
Output: none.

DL is stored in the byte at 0040:0196 (AL = 0) or 0040:0197 (AL = 1); the
ROM compares the attached peripheral's ID with them to decide whether it
is serial / parallel compatible. Any other AL does nothing. There is no
get service. No register changes.

Tested in MAME: the bytes at 0040:0196 / 0197 take the DL value; they
are restored at the end of the test.

Wrapped by pofo_serial_setid().

## INT 61h / 1Ch - Preset/Return peripheral data

Input: AH = 1Ch; AL = 0 preset, 1 return; BH = table entry (4..9);
if AL = 0: BL = data value, DX = I/O address.
Output: if AL = 1: BL = data value, DX = I/O address (BH unchanged).

The table is at 0040:01A3, 3 bytes per entry (value, address word). A
preset stores the entry and writes BL to port DX at once; on power-up
every entry with a non-zero address is written again. Entries 0..3 are
reserved: the ROM rejects them unless CX = 5858h (and then accepts
0..9). Any BH outside the allowed range makes the call do nothing, in
both directions (a return leaves BX and DX unchanged, no error is
signalled). AX, CX and all other registers are kept. To release an entry
preset it with address 0 (the ROM still writes the value to port 0).

Tested in MAME: the entry round-trips (address 0300h, value 5Ah) and the
initial content of entry 9 (address 0) is restored at the end.

Wrapped by pofo_serial_preset() and pofo_serial_entry() (CX is cleared so
the reserved entries stay protected).

## INT 61h / 1Eh - Get/Set clock tick speed

Input: AH = 1Eh; AL = 0 get, AL = 1 set with BX = 0 (tick every 128 s)
or 1 (tick every second, more power).
Output (get): BX = 0 or 1 (bit 04h of the byte at 0040:0125).

Set with any other BX is ignored (BX = 0FFFFh is a no-op); set returns
nothing (BX is unchanged). The ROM programs the timestamp counter at
port 8040h accordingly.

Tested in MAME: 0 after boot; set 1 then get returns 1; restored.

Wrapped by pofo_rom_tick_speed() (POFO_QUERY (-1) = query only; queries first, so it
returns the previous value).

## INT 61h / 1Fh - Get-key/NMI invoked screen refresh

Input: AH = 1Fh; AL = 0 get, AL = 1 set with DX = new state (DH NMI
refresh, DL key refresh; 0 off, 1 on; a byte with bit 7 set or above 1
is left unchanged).
Output (get): DX = DH (bit 08h) and DL (bit 10h of 0040:0125), each 0/1.

The Tech Ref says set returns the old state: the ROM returns nothing
on set (DX is unchanged). AL = 2 sets bit 01h of 0040:0127, not
documented and not wrapped.

Tested in MAME: 0/0 after boot; set 0101h then get returns 0101h;
restored.

Wrapped by pofo_rom_refresh_state() (POFO_QUERY (-1) = query only; queries first).

## INT 61h / 20h - Revectoring of INT 9h

Input: AH = 20h; AL = 0 get, AL = 1 set with DL = 0 disable, 1 enable.
Output (get): DL = 0 revectoring disabled, 1 enabled.
The guide: used to automatically revector INT 9h to the BIOS, which
prevents application software from setting up its own INT 9h (the
Portfolio keyboard IO address is not IBM compatible). Invoked
automatically on boot. The function table marks it "partly supported".

Tested in MAME: the state is 1 after boot. While enabled the ROM
restores the INT 9 vector continuously (tens of thousands of times
within seconds); after AX=2001h DL=0 an own INT 9 hook stays installed
and receives every key make/break.

Wrapped by pofo_rom_int9_revector() (POFO_QUERY (-1) = query only).

## INT 61h / 24h - Get/Set ROM/CCM space state

Input: AH = 24h; AL = 0 get, AL = 1 set with DL = new ROM state, DH =
new CCM state.
Output: DL, DH = the state before the call (for set too), CF = 1 on an
invalid value.

What is mapped at C000:0..DFFF:F: DL 0 internal applications ROM, 1 CCM
card A:, 2 CCM card B:, 3 expansion ROM; DH 0 CCM drives disabled, 1 A:
permanently enabled, 2 B: permanently enabled. The state is read from
port 8051h and the flags 20h/40h/01h of the byte at 0040:0137. A set
writes DL before it checks DH, and a DL above 3 clears bit 01h of
0040:0137 before failing, so an invalid set is not a no-op.

Tested in MAME: 0000h after boot; set 0101h then get returns 0101h
(card A: mapped and permanently enabled); restored to 0000h.

Wrapped by pofo_rom_space() (POFO_QUERY (-1) = query only, which selects AL = 0).

## INT 61h / 26h - Get/Set power control

Input: AH = 26h; AL = 0 get, AL = 1 set with DL = new state.
Output: DL = the state before the call (for set too; DH unchanged).

DL: 0 normal power-down on low battery, 1 prevent it but display a
warning, 2 prevent it without a warning. The state lives in bits 02h and
01h of the byte at 0040:0126: get returns 1 for 02h and 2 for 02h + 01h
(01h alone reads 0). Set 0 clears both bits, set 1 only sets 02h, set 2
only sets 01h, and a DL above 2 changes nothing (so 0FFh is a pure
query). Only 0 clears, and 2 takes effect only on top of 1, so set 2
from state 0 reads back as 0 and set 1 from state 2 stays 2 (ROM
quirk).

Tested in MAME: 0 after boot; the sequence 0, 1, 2 reads back 0, 1, 2
and the wrapper's set 2 from 0 reads back 2; restored.

Wrapped by pofo_rom_power() (POFO_QUERY (-1) = query only). A set issues 0, 1, ..,
state in turn, which works around the quirk above.

## INT 61h / 28h - Get/Set text/keyboard language

Input: AH = 28h; AL = 0 get, AL = 1 set with DX = new languages (DH text,
DL keyboard; a byte with bit 7 set is left unchanged); AL = 3 returns
ES:CX keyboard table and ES:DX language table pointers (not wrapped).
Output: DX = the languages before the call (for set too, as the Tech
Ref says).

The values are stored in the bytes 0040:012C (text) and 012D (keyboard).
The Tech Ref says they are 1, 2 or 3; a boot on a clean NVRAM leaves 0.
The ROM does not range check them.

Tested in MAME: 0000h after boot; set 0203h then get returns 0203h;
restored.

Wrapped by pofo_rom_language() (POFO_QUERY (-1) = query only: bit 7 set in both bytes
makes the set call a no-op that still returns the old value).

## INT 61h / 2Ch - Get BIOS version number

Input: AH = 2Ch.
Output: BX = offset of the version string ("1.072$", terminated by
'$'); DS is overwritten with 0040h.

The Tech Ref says DS:BX points at the string. In this ROM (handler at
E000:3C1A) the string is in the ROM segment E000h and DS is set to 0040h
(the handler stores its own DS where the caller's DS is restored), so
0040:BX is RAM; use E000:BX. The caller's DS is clobbered by the call.

Tested in MAME: BX = 2EFEh, DS = 0040h; E000:2EFE holds "1.072$".

Wrapped by pofo_rom_bios_version() (copies up to '$' from E000:BX like
pofo_rom_version() and restores DS).

## INT 61h / 2Dh - Turn system off

Input: AH = 2Dh. No output.
Like typing OFF: jumps to the ROM power-down routine, which saves all
registers and the stack, and powers down; it returns to the caller after
the machine is switched on again.

Tested in MAME: the program stops for good, the screen is kept and no key
wakes it (a soft reset does not help either), so the test runs in a MAME
instance of its own.

Wrapped by pofo_rom_off().

## INT 61h / 2Eh - Enable/Disable system status line

Input: AH = 2Eh; AL = 0 disable, AL <> 0 enable; DH = row, DL = column
of the status line on the logical screen. No output.
The guide lists DH/DL only for enable; the ROM uses them for disable
too: the line (38 characters, date, time and lock keys) is drawn over
VRAM at that position and the text it covered is saved; disable puts
that text back at the position given in DX, so pass the same one. Not
done in Graphics mode. Same as pressing the LOCK key.

Tested in MAME: enabled at row 7 col 0 the line "Tue 01 Jan 80 00:00
... INS" appears in row 7 (columns 0..37); after disable row 7 is blank
again and row 0 is untouched. Registers preserved.

Wrapped by pofo_screen_status_line(enable, pos).
