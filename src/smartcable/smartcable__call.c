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

    /* INT 61h may clobber SI/DI. The default convention's prologue saves
       them; with caller-saves the bcc DOS startup still needs SI intact
       after main returns, so save them here. */
#if __CALLER_SAVES__
#asm
    push si
    push di
#endasm
#endif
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
#if __CALLER_SAVES__
#asm
    pop di
    pop si
#endasm
#endif

    return smartcable_status;
}
