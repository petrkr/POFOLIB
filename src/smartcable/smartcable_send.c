#include "smartcable.h"
#include "smartcable_int.h"

int smartcable_send(buffer, size)
unsigned char *buffer;
unsigned int size;
{
    return smartcable__call(0x3000, buffer, size);
}
