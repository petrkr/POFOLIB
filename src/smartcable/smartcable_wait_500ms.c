#include "smartcable.h"
#include "smartcable_int.h"

int smartcable_wait_500ms()
{
    return smartcable__call(0x3004, 0, 0);
}
