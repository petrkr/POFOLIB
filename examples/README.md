# Examples

Not built by the tests. Each: `make -C examples/NAME` (needs bcc/dev86); builds `NAME.com`. Run-tested in MAME (smartcable has no peer there and reports "no answer").

- hello: tiny_con_puts and tiny_fmt (%s %u %d %x %i), module tiny only.
- box: pofo_clear_screen, single and double pofo_draw_box_ex.
- cursor: pofo_set_cursor_mode (one labelled line per mode, restores the old mode) and pofo_gotoxy.
- dialog: pofo_dialog_extent + screen save/restore around pofo_message_dialog, then pofo_error_dialog.
- menu: two-level menu on pofo_menu_getsize/pofo_menu_show with an explicit level stack and per-level screen save.
- edit: pofo_line_edit to enter an IPv4 address, parsed to unsigned char[4], printed with %i.
- smartcable: one smartcable_exchange round trip, prints status and received count.
- tiny_only: only module tiny in the archive; smallest .COM.
- lowmem: no libdos; own start.c, `-C-c -C-f`, `-x` link (see its README.md).
