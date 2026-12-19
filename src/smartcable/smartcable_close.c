#include "smartcable.h"
#include "smartcable_int.h"

int smartcable_close()
{
    return smartcable__call(0x3003, 0, 0);
}
