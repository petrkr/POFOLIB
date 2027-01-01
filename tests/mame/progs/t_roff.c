#include "t_util.h"
#include "pofo_rom.h"
int main()
{
    tiny_con_puts("OFF\r\n");
    pofo_rom_off();
    tiny_con_puts("BACK\r\n");
    return 0;
}
