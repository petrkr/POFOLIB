#include "smartcable.h"
#include "smartcable_int.h"

int smartcable_receive(buffer, size, received)
unsigned char *buffer;
unsigned int size;
unsigned int *received;
{
    int status;

    status = smartcable__call(0x3001, buffer, size);
    if (smartcable__count > size)
        smartcable__count = size;
    *received = smartcable__count;
    return status;
}
