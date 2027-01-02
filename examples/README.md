# Examples

Not built by the tests. `make -C examples/NAME` (bcc/dev86) builds `NAME.com`.
Run-tested in MAME (smartcable has no peer there: "no answer").

- hello: `tiny_con_puts`, `tiny_fmt` (`%s %u %d %x %i`); module tiny only.
- box: `pofo_screen_clear`, single and double `pofo_box_draw_ex`.
- cursor: `pofo_screen_cursor` per mode (restores the old one), `pofo_screen_goto`.
- dialog: `pofo_dialog_extent` + screen save/restore around `pofo_dialog_message`, then `pofo_dialog_error`.
- menu: two-level menu on `pofo_menu_size/show`, explicit level stack, per-level screen save.
- edit: `pofo_edit_line` for an IPv4 address, parsed to `unsigned char[4]`, printed with `%i`.
- smartcable: one `smartcable_exchange` round trip; prints status and count.
- tiny_only: only module tiny in the archive; smallest `.COM`.
- lowmem: no libdos; own `start.c`, `-C-c -C-f`, `-x` link (its README.md).
