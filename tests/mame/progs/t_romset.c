/* ROM settings: INT 61h Fn 1Eh, 1Fh, 24h, 26h, 28h. Each prints
   "<id> <initial> <set ret> <query> <restore ret> <query>": tick (T)
   and refresh (F) on one line, space (M, ROM and CCM 1 = card A:) and
   power (P, sets 2, 1, 0 in turn: <initial> <ret of 2> <ret of 1>
   <ret of 0> <query>) on the next, language (L) and the current application (A, 0 at the
   DOS prompt) on the last. Every
   setting is restored at the end. */
#include "t_util.h"
#include "pofo_rom.h"

static void pr(id, a, b, c, d, e, end)
char *id, *end;
int a, b, c, d, e;
{
    tiny_fmt(t_line, "%s %u %u %u %u %u%s", id, a, b, c, d, e, end);
    tiny_con_puts(t_line);
}

int main()
{
    int a, b, c, d, e;

    a = pofo_rom_tick_speed(POFO_QUERY);
    b = pofo_rom_tick_speed(a ^ 1);
    c = pofo_rom_tick_speed(POFO_QUERY);
    d = pofo_rom_tick_speed(a);
    e = pofo_rom_tick_speed(POFO_QUERY);
    pr("T", a, b, c, d, e, " ");

    a = pofo_rom_refresh_state(POFO_QUERY);
    b = pofo_rom_refresh_state(0x0101);
    c = pofo_rom_refresh_state(POFO_QUERY);
    d = pofo_rom_refresh_state(a);
    e = pofo_rom_refresh_state(POFO_QUERY);
    pr("F", a, b, c, d, e, "\r\n");

    a = pofo_rom_space(POFO_QUERY);
    b = pofo_rom_space(0x0101);
    c = pofo_rom_space(POFO_QUERY);
    d = pofo_rom_space(a);
    e = pofo_rom_space(POFO_QUERY);
    pr("M", a, b, c, d, e, " ");

    a = pofo_rom_power(POFO_QUERY);
    b = pofo_rom_power(2);
    c = pofo_rom_power(1);
    d = pofo_rom_power(0);
    e = pofo_rom_power(POFO_QUERY);
    pofo_rom_power(a);
    pr("P", a, b, c, d, e, "\r\n");

    a = pofo_rom_language(POFO_QUERY);
    b = pofo_rom_language(0x0203);
    c = pofo_rom_language(POFO_QUERY);
    d = pofo_rom_language(a);
    e = pofo_rom_language(POFO_QUERY);
    pr("L", a, b, c, d, e, " ");
    tiny_fmt(t_line, "A %u\r\n", pofo_rom_app());
    tiny_con_puts(t_line);
    return 0;
}
