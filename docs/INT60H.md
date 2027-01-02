# INT 60h - ROM extended services

Source: portfolio.wz.cz/programm/pgm_in60.htm (HTTP only). Functions:
00h, 01h, 02h, 03h, 08h, 09h, 0Fh, 10h, 12h, 14h. "Tested" = MAME with the
real ROM. Input/output are register names; DS:SI etc. are far pointers.

## 00h - Get ROM version
- In: none. Out: DS:DX = zero-terminated string.
- Tested: "1.072" (constant); only DS, DX change.

## 01h - Line editor
- In: DS:SI = control structure (below). Out: AX = exit key.
- Edits one line, optionally boxed, longer than the screen (scroll margins).
- Target buffer: max + 1 bytes, pre-fill for a default. Box subtracts 2 from
  `wid`; a prompt reduces the edit area further.
- Key codes: AL = ASCII, AH = 0 ('A' = 0041h); extended AL = scan, AH = 1
  (left = 0148h); DIP-specific AH = 2/3 (undelete markers 0201h before and
  0202h after undeleted chars).
- `ep_fn` getkey callback must use BIOS INT 16h AH=00h (DOS AH=08h fails)
  and preserve SI and DS (BX, CX, DX, DI may change).
- Cursor flicker/jumps are normal ROM behaviour.

```
ep_targ dw,dw  far ptr to string (zero-terminated), edit in place
ep_pos  dw     initial byte position (0-based)
ep_max  dw     max length
ep_xpos db     screen x (0-based)
ep_ypos db     screen y (0-based)
ep_mode db     2 = clear string on entry, 0 = keep
ep_hit  dw     key processed before reading input
ep_tit  dw,dw  far ptr: 'TITLE',0,'PROMPT',0,0
ep_exit dw,dw  FAR ptr to array of 16-bit exit keycodes (the source page
               shows one dw: wrong, fields after it shift by 2 and it crashes)
ep_fn   dw,dw  far ptr to getkey routine, key in AX
ep_wid  db     max box/screen width
ep_wind db     0FFh none, 0 single box, 1 double box
ep_res  dw,dw  reserved
ep_udel dw,dw  far ptr to undelete routine (dummy: ret far); DS:BX = deleted
               text, AH = 0 backspace / 1 delete key
```

## 02h - Get current application
- In: DL = 0FFh. Out: AL = 0 none, 1 Worksheet, 2 Diary, 3 Editor,
  4 Address Book, 5 Calculator, 6 Setup, 7 Applications menu.
- ROM returns the byte at 0098:02B6 for any DL; DL <> 0FFh also stores DL
  (and ES:BX, a hook) there: only 0FFh is a pure get. AH stays 02h.
- Tested: 0 at the DOS prompt. Wrapped by `pofo_rom_app` (AH cleared).

## 03h - Editor hooks (EDHO_*), not wrapped
AL selects the hook, for apps spawned from the Editor.

| AL | name | in | out |
|----|------|----|-----|
| 0 | GOTO | CX = count (negative = back), DX = 1 char, 2 word, 3 line, 4 line start/end, 5 paragraph start/end, 6 file start/end | AX = chars moved |
| 1 | GET | - | BX = column offset, DX = line |
| 2 | REF | BX = cursor override (0 none, 1 top margin, 2 center, 3 bottom; only if cursor outside margins), DX = flag override ORed with internal bits (0 default, 1 line, 2 paragraph, 4 offset, 8 check margins, 10h border, 20h full redraw) | - |
| 3 | LOC | - | ES:BX = text at cursor |
| 4 | INS | ES:BX = ASCIIZ string; inserts at cursor, cursor to its end | AX = 0 failed |
| 5 | DEL | CX = count (negative = backspace, positive = Delete), DX = 0 keeps chars out of the Undelete buffer | AX = 0 failed |

## 08h - Screen save/restore
- In: AL = 0 save chars, 1 save chars+attributes, 2 restore chars,
  3 restore chars+attributes; BH = page; DS:SI = buffer; CX = bottom-right,
  DX = top-left (inclusive). Out: none (the page's "DS:DX version" is a
  copy-paste error).
- Wrapped by `pofo_screen_save/restore` (AL = 0 / 2).

## 09h - Draw box
- In: AL = 0 single / 1 double, BH = page, CX = bottom-right, DX = top-left.
  Out: none.

## 0Fh - Menu
- In: AL bits 0-2 = type (0 single, 1 double), bits 3-7 = max height in
  rows incl. borders (0 = no limit); BH = page; CH = top line; CL = selected
  item (title excluded); DX = top-left; DS:SI = menu text, double-zero
  terminated (first line = title, "" for none); ES:DI = values text, one
  string per item (no title), double-zero terminated, DI = 0FFFFh = none.
- Out: AX = -1 on ESC, else AH = top line, AL = selected line.
- Type 0 (single) only draws an empty box + title and returns at once (AX
  undefined). Type 1 blocks until ESC/Enter, then redraws the box
  single-line and leaves it: the ROM does not restore the screen (same as
  12h), and has no submenu logic (a second call draws an independent menu).
- Static SI in inline asm needs `mov si,#_label` (with `#`). ES = DS; loading
  the values offset into ES too draws no values.
- The height bits limit visible rows (10 items, height 4: 2 visible, ROM
  scrolls). Depth 0 overflows in 40x8 mode: always set a limit.
- Box size (m = max(strlen(title), strlen(items)), n = items): right col =
  left + m + 3 without values; left + m + max(strlen(values)) + 4 with
  (values right-aligned); bottom row = top + n + 1 (or shorter by the
  limit). Control chars below 20h in values count 2 columns.
- Width is not clipped: in 40x8 everything past col 39 wraps onto the next
  rows and garbles the box (col 39 still fits); in PC modes the box is on the
  80x25 virtual screen. Keep right col < logical columns (INT 61h/0Dh).
- Wrapped by `pofo_menu_show` / `pofo_menu_draw`.

## 10h - Box area calculation
- In: DX = top-left, DS:SI = menu text, ES:DI = values text (AL, BX, CX
  ignored). Out: AH = AL = items incl. title, BX = save bytes, CX =
  bottom-right. DX is destroyed.
- Width differs from 0Fh with values: 10h uses max(maxItem + maxValue + 1,
  title + 1) + 4 (maxItem excludes title), 0Fh draws max(title, items) +
  maxValue + 5. A long title makes 10h too narrow (title 16, items 7, value
  5: 21 vs 26 drawn). Without values, or title <= longest item, they agree.
  BX = rows x 10h's own columns.
- Tested: 4 items at (2,2) -> AH = AL = 4, BX = 75, CX = (6,16).
- `pofo_menu_size` does not call 10h; it computes the 0Fh geometry.

## 12h - Message window
- In: BH = page, DX = top-left, DS:SI = text (double-zero terminated, first
  line = title). Out: none.
- Double-line box, returns at once, no auto-restore: caller saves/restores.
  Wrapped by `pofo_dialog_message`.

## 14h - Error window
- In: BH = page, DX = top-left, CX = non-zero, DS:SI = text as 12h. Out: none.
- Blocks until a key, then the ROM erases it and restores the screen.
  Wrapped by `pofo_dialog_error`.
