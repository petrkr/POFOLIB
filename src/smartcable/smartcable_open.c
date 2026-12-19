#include "smartcable.h"
#include "smartcable_int.h"

int smartcable_open()
{
    return smartcable__call(0x3002, 0, 0);
}
