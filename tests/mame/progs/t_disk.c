/* Non-destructive INT 61h disk services. Prints "S <size of C:>
   <setsize(9999)> <setsize(4)>" (both out-of-range, return the maximum
   without formatting) and "V <A: valid> <B: valid> <drive 2 valid>". */
#include "t_util.h"
#include "pofo_disk.h"

int main()
{
    tiny_fmt(t_line, "S %u %u %u\r\n", pofo_disk_size(), pofo_disk_setsize(9999),
             pofo_disk_setsize(4));
    tiny_con_puts(t_line);
    tiny_fmt(t_line, "V %d %d %d\r\n", pofo_disk_valid(0), pofo_disk_valid(1),
             pofo_disk_valid(2));
    tiny_con_puts(t_line);
    return 0;
}
