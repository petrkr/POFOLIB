#include "smartcable.h"
#include "smartcable_int.h"

unsigned int smartcable__count;

static unsigned char *smartcable_buffer;
static unsigned int smartcable_size;
static unsigned int smartcable_action;
static unsigned char smartcable_status;

int smartcable__call(action, buffer, size)
unsigned int action;
unsigned char *buffer;
unsigned int size;
{
    smartcable_action = action;
    smartcable_buffer = buffer;
    smartcable_size = size;

#asm
    push ds
    mov ax,_smartcable_action
    mov dx,_smartcable_buffer
    mov cx,_smartcable_size
    int 0x61
    pop ds
    mov _smartcable_status,dl
    mov _smartcable__count,cx
#endasm

    return smartcable_status;
}
