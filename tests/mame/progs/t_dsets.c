/* Formats C: to 64 Kbytes; the system reboots, so nothing is printed
   after (run only in a MAME of its own). */
#include "t_util.h"
#include "pofo_disk.h"

int main()
{
    tiny_con_puts("SET\r\n");
    pofo_disk_setsize(64);
    tiny_con_puts("BACK\r\n");
    return 0;
}
