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
