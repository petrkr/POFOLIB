/* Calls every public function once; link-only, never run. */
#include "pofo_screen.h"
#include "pofo_box.h"
#include "pofo_dialog.h"
#include "pofo_menu.h"
#include "pofo_edit.h"
#include "pofo_rom.h"
#include "pofo_gfx.h"
#include "pofo_pff.h"
#include "pofo_event.h"
#include "pofo_sound.h"
#include "pofo_disk.h"
#include "pofo_serial.h"
#include "tiny.h"
#include "smartcable.h"

char buf[64];
char save[200];
char value[16];
unsigned int exit_keys[2];
unsigned char io[8];
unsigned int n;

int main()
{
    unsigned int br;

    pofo_screen_clear();
    pofo_screen_cursor(POFO_CURSOR_BLOCK);
    pofo_screen_goto(POFO_COORD(2, 1));
    n = pofo_screen_cursor(POFO_QUERY);
    n = pofo_screen_vpos(POFO_QUERY);
    pofo_screen_vmove(POFO_SCREEN_DOWN, 1);
    pofo_screen_flush();
    pofo_screen_status_line(0, POFO_COORD(7, 0));
    n = pofo_screen_size();
    n = pofo_screen_mode(POFO_SCREEN_40X8);
    pofo_screen_save(POFO_COORD(0, 0), POFO_COORD(1, 9), save);
    pofo_screen_restore(POFO_COORD(0, 0), POFO_COORD(1, 9), save);
    pofo_box_draw(POFO_COORD(0, 0), POFO_COORD(3, 9));
    pofo_box_draw_ex(POFO_COORD(0, 0), POFO_COORD(3, 9), POFO_BOX_DOUBLE, 0);
    pofo_dialog_message(POFO_COORD(1, 1), "text", "title");
    pofo_dialog_error(POFO_COORD(1, 1), "error");
    br = pofo_dialog_extent(POFO_COORD(1, 1), "text", 0);
    pofo_menu_size(POFO_COORD(0, 0), "Menu\0a\0b\0\0", 0, &br);
    pofo_menu_show(POFO_COORD(0, 0), "Menu\0a\0b\0\0", 0, 0, 0, 0);
    pofo_menu_draw(POFO_COORD(0, 0), "Menu\0a\0b\0\0", 0, 0, 0, 0);
    pofo_edit_line(POFO_COORD(1, 1), "T", "P", value, 10, 12, POFO_EDIT_MODE_KEEP_ON_ENTRY,
                   POFO_BOX_SINGLE, exit_keys);
    n = pofo_rom_version(buf, sizeof(buf));
    n = pofo_rom_int9_revector(POFO_QUERY);
    n = pofo_rom_app();
    n = pofo_rom_bios_version(buf, sizeof(buf));
    n = pofo_rom_tick_speed(POFO_QUERY);
    n = pofo_rom_refresh_state(POFO_QUERY);
    n = pofo_rom_space(POFO_QUERY);
    n = pofo_rom_power(POFO_QUERY);
    n = pofo_rom_language(POFO_QUERY);
    pofo_rom_off();
    n = pofo_disk_size();
    n = pofo_disk_valid(0);
    n = pofo_disk_format(0);
    n = pofo_disk_setsize(8);

    n = pofo_serial_params();
    n = pofo_serial_id();
    pofo_serial_setid(0, 0);
    pofo_serial_preset(4, 0, 0);
    n = pofo_serial_entry(4, buf);

    pofo_gfx_mode(1);
    pofo_gfx_target(0x0780);
    pofo_gfx_clear(0);
    pofo_gfx_clip(0, 0, 239, 63);
    pofo_gfx_pattern(0x55AA);
    n = pofo_gfx_font(buf);
    n = pofo_gfx_font(pofo_pff_6x9);
    n = pofo_gfx_font(pofo_pff_4x6);
    pofo_gfx_pixel(1, 1, POFO_GFX_SET);
    pofo_gfx_hline(0, 2, 40, POFO_GFX_SET);
    pofo_gfx_vline(3, 0, 20, POFO_GFX_XOR);
    pofo_gfx_fill(10, 10, 30, 20, POFO_GFX_PAT);
    pofo_gfx_rect(8, 8, 34, 24, POFO_GFX_SET);
    pofo_gfx_text(50, 10, "AB", POFO_GFX_SET);
    pofo_gfx_bitmap(100, 10, 4, 4, buf, 0, POFO_GFX_COPY);
    n = pofo_gfx_text_width("AB");
    n = pofo_gfx_line_pitch();
    pofo_gfx_flush(0, 63);
    pofo_gfx_mode(0);

    n = pofo_event_init(POFO_EV_SCREEN_MODE, 0);
    n = pofo_event_done(POFO_EV_ALL);

    pofo_sound_effect(POFO_SOUND_EFFECT_BEEP);
    pofo_sound_tone(0x30, 10);
    pofo_sound_dial("123");
    n = pofo_sound_state(POFO_SOUND_STATE_MUTE, POFO_QUERY);

    n = tiny_str_len(buf);
    tiny_str_copy(buf, "abc");
    tiny_mem_copy(buf, save, 4);
    tiny_con_write(buf, 3);
    tiny_con_puts(buf);
    tiny_fmt(buf, "%s %u %d %x %i", "a", 1, -2, 3, io);
    tiny_put_hex2(buf, 1);
    tiny_put_udec(buf, 1);

    smartcable_open();
    smartcable_close();
    smartcable_wait_500ms();
    smartcable_send(io, 4);
    smartcable_receive(io, 4, &n);
    smartcable_exchange(io, 4, io, 4, &n, 3);
    return 0;
}
