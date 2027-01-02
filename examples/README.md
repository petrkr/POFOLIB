# Examples

Not built by the tests. Each: `make -C examples/NAME` (needs bcc/dev86); builds `NAME.com`. Run-tested in MAME (smartcable has no peer there and reports "no answer").

- hello: tiny_con_puts and tiny_fmt (%s %u %d %x %i), module tiny only.
- box: pofo_screen_clear, single and double pofo_box_draw_ex.
- cursor: pofo_screen_cursor (one labelled line per mode, restores the old mode) and pofo_screen_goto.
- dialog: pofo_dialog_extent + screen save/restore around pofo_dialog_message, then pofo_dialog_error.
- menu: two-level menu on pofo_menu_size/pofo_menu_show with an explicit level stack and per-level screen save.
- edit: pofo_edit_line to enter an IPv4 address, parsed to unsigned char[4], printed with %i.
- smartcable: one smartcable_exchange round trip, prints status and received count.
- tiny_only: only module tiny in the archive; smallest .COM.
- lowmem: no libdos; own start.c, `-C-c -C-f`, `-x` link (see its README.md).
