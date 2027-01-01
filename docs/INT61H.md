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

Wrapped by pofo_screen_mode() (POFO_SCREEN_GET = get).

## INT 61h / 10h - Get/Set virtual screen position

Input: AH = 10h; AL = 0 get, AL = 1 set with DH = row, DL = column of the
40x8 window's top left on the logical screen.
Output (get): DX = position.

Tested in MAME: get returns 0,0 initially and follows AH=11h moves. Set
not tested.

## INT 61h / 11h - Move virtual screen

Input: AH = 11h; AL = number of lines/columns; DL = direction (1 up,
2 down, 3 left, 4 right). Static or Tracked PC mode only; same effect as
Alt+cursor.

Tested in MAME: right 3 -> position 0,3, then down 2 -> 2,3 in both
Static and Tracked; AX and DX unchanged. Left/up only partly confirmed.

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

Wrapped by pofo_sound_state() (-1 = query only; what 0..4 = the five
pairs; DX is cleared before the get, so 0..3 return 0/1).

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

Wrapped by pofo_rom_int9_revector() (-1 = query only).
