# int 60h - Atari Portfolio ROM BIOS extended services

Source: http://portfolio.wz.cz:8080/programm/pgm_in60.htm (plain HTTP only,
no TLS - fetch with curl, not a tool that upgrades to https, which fails
with WRONG_VERSION_NUMBER on this host). Page last updated 25.12.2000,
author zdenek.buk@seznam.cz.

Function list: 00h Get version, 01h Line Editor, 02h Get current
application, 03h Editor hooks (EDHO_*), 08h Screen Save/Restore, 09h Draw
Box, 0Fh Menu Handling, 10h Box Area Calculation, 12h Message windows, 14h
Error windows.

## INT 60h / 00h - Get version number (of ROMs)
Input: none.
Output: DS:DX = version number (zero-terminated string).
Tested in MAME: returns "1.072" (a constant in the ROM); only DS and DX
change.

## INT 60h / 01h - Line Editor
Input: DS:SI = pointer to editor control structure.
Output: AX = the character which caused termination.

Edits a line of text, optionally boxed, possibly longer than screen width
(scroll margins at either end). Control structure (all fields in order):

```
ep_targ dw ?    ; far ptr (seg:off, 2 words) to string to edit/result. Zero-terminated.
ep_pos  dw ?    ; initial byte position into text on entry (0-based)
ep_max  dw ?    ; max length of edited string
ep_xpos db ?    ; screen xpos (0-based)
ep_ypos db ?    ; screen ypos (0-based)
ep_mode db ?    ; 2 = clear string as editing starts (e.g. file load); 0 = don't clear (e.g. editing a cell)
ep_hit  dw ?    ; initial keypress processed before reading user input (char preprocessing)
ep_tit  dw ?    ; far ptr to box title+prompt: db 'TITLE',0,'PROMPT',0,0
        dw ?
ep_exit dw ?    ; FAR ptr (seg:off, 2 words) to array of exit keycodes
        dw ?    ;   (see KEYCODES below). CONFIRMED far by hands-on test -
                ;   the source page's original text showed only one "dw ?" line
                ;   here, which reads as near/single-word, but that is
                ;   WRONG: treating it as near shifts every field after
                ;   it by 2 bytes and crashes (MAME "unmapped program
                ;   memory read", blank screen, no editor box drawn).
ep_fn   dw ?    ; far ptr to getkey routine; routine returns a 16-bit keycode in AX
        dw ?
ep_wid  db ?    ; max box or screen width
ep_wind db ?    ; 0FFh = no box, 0 = single-line box, 1 = double-line box
ep_res  dw ?    ; reserved
        dw ?
ep_udel dw ?    ; far ptr to undelete routine, called on every char delete.
        dw ?    ;   If unneeded, use a dummy (ret far). DS:BX -> deleted text,
                ;   AH=0 for left delete (backspace), AH=1 for right delete
                ;   (delete key). Avoid changing segment registers.
```

Notes:
1. Target buffer must be at least max+1 bytes (room for zero terminator).
2. For a default string, pre-fill the target buffer, zero-terminated.
3. Exit-key array entries are 16-bit: top nibble 0 for standard ASCII
   chars, 1 for control chars (home/end/etc).
4. KEYCODES: normal ASCII = AL=ASCII code, AH=0 (e.g. 'A' = 0x0041).
   Extended keys = AL=scan code, AH=1 (e.g. left arrow = 0x0148).
   Special DIP-specific keys = AL=code, AH=2/3 (e.g. undelete-block markers
   are 0x0201 before and 0x0202 after undeleted chars, always inserted,
   no ^ processing).
5. If a box is specified, 2 bytes are subtracted from `wid` for editing.
6. A prompt similarly reduces the usable play area.

**Tested behaviour**: `ep_fn`'s getkey callback must use **BIOS int 16h
AH=00h**, not DOS int 21h AH=08h (which fails here). The ROM needs **SI
and DS preserved** across the getkey callback (BX, CX, DX and DI may
change; tested in MAME). "Cursor flicker/jumps during editing" is normal
ROM behavior (also seen in the native File Server filename editor), not
a bug.

## INT 60h / 02h - Get current application
Input: DL = 0xFF (-1).
Output: AL = current application:
  0 not in application, 1 Worksheet, 2 Diary, 3 Editor, 4 Address Book,
  5 Calculator, 6 Setup, 7 Applications menu.

The ROM (handler at EA0C:0753) returns the byte at 0098:02B6 in AL for
any DL; with DL <> 0FFh it also stores DL there and ES:BX in the
following three words (a hook the ROM calls later), so only DL = 0FFh is
a pure get. AH is left as 02h.

Tested in MAME: AL = 0 at the DOS prompt.

Wrapped by pofo_rom_app() (AH cleared).

## INT 60h / 03h - Reserved for custom add-ins (Editor hooks, EDHO_*)

5 hooks let an app spawned from the Editor access limited internal editor
functions. Dispatch: AL selects sub-function per hook below; call int 60h/03h.

### EDHO_GOTO (AL=0) - Move the cursor position
Input: AL=0, CX=repetition count (negative = backwards), DX=movement type
  (1=character, 2=word, 3=line, 4=start/end of line, 5=start/end of
  paragraph, 6=start/end of file).
Output: AX = number of characters moved.

### EDHO_GET (AL=1) - Get the cursor position
Input: AL=1.
Output: BX = column offset, DX = line number.

### EDHO_REF (AL=2) - Refresh the screen
Input: AL=2, BX=cursor location override, DX=invalid flag override.
Output: none.
Cursor override applies only if cursor is outside scroll margins, forces
refresh from: 0=do nothing, 1=top scroll margin, 2=center, 3=bottom scroll.
Flag override is 5 bits ORed with existing internal bits: 0=default
override, 1=refresh current line, 2=refresh current paragraph, 4=refresh
current offset, 8=check within scroll margins, 0x10=refresh border/frame,
0x20=complete redraw.

### EDHO_LOC (AL=3) - Get location of character at cursor
Input: AL=3.
Output: ES:BX = address of text (RAM address of char at cursor).

### EDHO_INS (AL=4) - Insert string into text
Input: AL=4, ES:BX = address of ASCIIZ string to insert.
Output: AX = 0 if failed.
Inserts at current cursor position, moves cursor to end of inserted string.

### EDHO_DEL (AL=5) - Delete characters from text
Input: AL=5, CX = number of characters to delete (negative = simulates
  backspace, positive = simulates Delete), DX = 0 prevents deleted chars
  going into the Undelete buffer.
Output: AX = 0 if failed.

## INT 60h / 08h - Screen Save/Restore
Input:
  AL = sub-service: 0=save chars only, 1=save chars+attributes,
       2=restore chars only, 3=restore chars+attributes
  BH = video page number
  DS:SI = buffer to store/read saved screen RAM
  CX = bottom-right of screen area (inclusive)
  DX = top-left of screen area (inclusive)
Output: none documented (the page's stated output "DS:DX version string"
  is a copy-paste artifact from AH=00h, not real - confirmed by prior
  pofo_screen_save/restore hardware testing: this call has no output
  registers of interest).
This is what pofo_screen_save/pofo_screen_restore wrap
(AL values there are 0x00 save-chars-only / 0x02 restore-chars-only,
matching this doc exactly).

## INT 60h / 09h - Draw Box
Input: AL = type (0=single line, 1=double line), BH = video page number,
  CX = bottom-right of box, DX = top-left of box.
Output: none.
Draws a box at the specified location.

## INT 60h / 0Fh - Menu Handling
Input:
  AL bits 0-2 = type (0=single line box, 1=double line box)
  AL bits 3-7 = max depth of menu (including borders); 0 = no depth checking
  BH = video page number
  CH = last top line (which menu line appears at top of screen)
  CL = last selected item (relative to menu text, title excluded)
  DX = top left of box
  DS:SI = menu text, double-zero-terminated
  ES:DI = values text, double-zero-terminated (DI=0xFFFF = no values text);
  the source page calls it "defaults text". One string per item, drawn
  right of the item - in practice the item's current value/setting.
Output:
  AX = -1 if ESC pressed
  else AH = top line, AL = selected line
Draws a menu at DX. First line of menu text is the title (no matching
values-text entry; use empty string for no title). If depth bits are 0,
no depth checking. Single-line type just draws an empty box+title and
returns immediately - no selection loop. Otherwise runs the selection UI;
once an item is picked, the box becomes single-line and control returns to
caller - the ROM does NOT auto-restore the screen underneath, same
save/restore burden as AH=12h.

**Confirmed by hands-on testing:**
- `AL=0x01` (type=1, depth=0) with a static SI pointer needs `mov si,#_label`
  (the `#` prefix, address-of) - `mov si,_label` without `#` reads the first
  bytes of the buffer as an address instead, corrupting memory (garbled
  boxes, Atari beep/hang). Values text is ES:DI with ES = the
  data segment (DS); DI=0xFFFF means no values text. Loading the
  values offset into ES as well makes the ROM read the wrong segment
  and draw no values (tested in MAME).
- Selection loop genuinely blocks until ESC or Enter; cursor navigation
  (arrows) and blinking cursor work as expected. AL=0 (single-line) truly
  returns immediately with no selection UI - confirmed empirically, AX on
  return in that case is garbage/undefined (observed 0x0AD9), not
  meaningful.
- **After the selection loop ends (ESC or item picked), the ROM redraws the
  box as single-line and leaves it on screen** - it does NOT restore what
  was underneath. This holds for both ESC and a normal item selection.
  Manual save/restore (same burden as AH=12h) is required to clean it up.
- **Depth bits (AL bits 3-7) are a visible-height limit in screen rows,
  NOT a submenu-nesting depth.** With 10 menu items and depth=4, only 2
  items were visible at a time with the ROM handling scroll automatically
  (arrow-key scroll past the visible window). With depth=0 (no limit) and
  10 items on the native 40x8 display, the menu overflows and visibly
  wraps/breaks - the ROM does NOT clip to the physical screen size on its
  own. This only manifests on the native Portfolio display mode (40x8);
  the ROM likely assumes it might be running in the PC-compatible 80x25
  virtual mode (Alt+arrow scrolled) where 10 items would fit fine, so it
  doesn't defensively clip for the smaller native mode. **Always set an
  explicit depth limit sized to the available on-screen rows when running
  in 40x8 mode** - don't rely on AL depth=0.
- **Box geometry drawn by AH=0Fh (from the ROM code, tested in MAME).**
  m = max(strlen(title), strlen(items)), n = number of items. Without
  values: right col = left + m + 3. With values: right col = left + m +
  max(strlen(values)) + 4 (border, space, item column m wide, space,
  value column, space, border; values right-aligned). Bottom row = top +
  n + 1; the AL row limit can make it shorter. Control characters below
  20h in values count as 2 columns.
- **Width is not clipped (tested in MAME).** In 40x8 mode the ROM writes
  the screen linearly, so anything past col 39 wraps onto the next rows
  and wrecks the box (the hidden part is not reachable, the garbage stays
  after ESC); a right border at col 39 still fits, one column more
  already breaks it. In Static/Tracked PC mode (logical 80x25, see
  docs/INT61H.md) the whole box is drawn on the virtual screen and the
  part outside the 40x8 window is reached with Alt+cursor. Fit the box
  to INT 61h/AH=0Dh's logical width: right col < logical columns.
- The ROM has no submenu/nesting logic of its own: calling AH=0Fh a second
  time (e.g. after a non-ESC selection) just draws an independent second
  menu whereever DX points (tested with two menus side by side, not
  cascaded) - "return to the previous menu after ESC on the submenu" and
  any breadcrumb/nesting behavior is entirely the caller's responsibility
  in C, same as the save/restore burden above.

**AH=10h confirmed working exactly as documented**: for a 4-item menu (title "Sample menu" + Item1/2/3) called
with DX=top_left=POFO_COORD(2,2), got back AH=AL=0x04 (4 items incl.
title - correct), BX=0x4B (75 bytes), CX=0x0610 (bottom_right =
POFO_COORD(6,16)). Cross-checked: width = 16-2+1 = 15 cols, height =
6-2+1 = 5 rows, 15*5 = 75 - matches BX exactly. Use this to size the
pofo_screen_save buffer and bottom_right for a menu instead of computing
it by hand.

## INT 60h / 10h - Box Area Calculation
Input: DX = top left of box, DS:SI = menu text (double-zero-terminated),
  ES:DI = values text (double-zero-terminated).
Output: AH = AL = number of items (including title), BX = number of bytes
  needed to save the screen for this menu (excludes attributes), CX =
  bottom-right of box.
Computes screen-save byte count and box extent for a menu without drawing
it. **DX is destroyed by this call.** Reads only DX, DS:SI and ES:DI (AL,
BX, CX are ignored; from the ROM code, tested in MAME).
**Its width does not match AH=0Fh when values are used** (from the ROM
code, tested in MAME): AH=10h uses max(maxItem + maxValue + 1,
title + 1) + 4 columns, where maxItem excludes the title, while AH=0Fh
draws max(title, items) + maxValue + 5. A title longer than the items
therefore makes AH=10h's box too narrow (e.g. title 16, items 7, value 5:
AH=10h 21 columns, drawn 26). Without values, or with a title no longer
than the longest item, both agree. BX is rows x AH=10h's own columns.
pofo_menu_getsize does not call AH=10h; it computes the AH=0Fh geometry
(see AH=0Fh above).

## INT 60h / 12h - Message windows
Input: BH = video page number, DX = top left of box, DS:SI = message text
  (double-zero-terminated).
Output: none.
Displays DS:SI text in a double-line box; first line is the title. Used
for info messages like "Loading", "Saving", etc. (this is what
pofo_message_dialog wraps). No auto-restore - caller must save/restore the
screen underneath, same as menu handling.

## INT 60h / 14h - Error windows
Input: BH = video page number, DX = top left of box, CX = must be
  non-zero, DS:SI = error text (double-zero-terminated).
Output: none.
Displays DS:SI text in a double-line box; first line is the title. Blocks
until a keypress, then the ROM erases it itself and restores what was
underneath (confirmed by direct test, see pofo_error_dialog) - unlike AH=12h, no manual save/restore needed.
