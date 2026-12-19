/* smartcable: one request/response round trip over the serial smart
   cable and a status report. Demonstrates smartcable_exchange (opens
   the port, sends with sync retries, waits, receives, closes).
   Modules: smartcable, tiny. Needs a peer: without a cable (or in an
   emulator) it ends with a non-zero status, printed as "no answer". */
#include "smartcable.h"
#include "tiny.h"

static unsigned char request[4] = { 0x01, 0x02, 0x03, 0x04 };
static unsigned char response[16];
static char out[48];

/* Clear the screen and home the cursor (INT 10h). */
static void cls()
{
#asm
    mov ax,#$0600
    mov bh,#7
    xor cx,cx
    mov dx,#$0727
    int $10
    mov ah,#2
    xor bx,bx
    xor dx,dx
    int $10
#endasm
}

int main()
{
    unsigned int received;
    int status;

    cls();
    tiny_con_puts("smartcable: one exchange, 4 B sent\r\nWaiting for the peer...\r\n");
    received = 0;
    status = smartcable_exchange(request, sizeof(request), response,
                                 sizeof(response), &received, 3);
    tiny_fmt(out, "status=%d received=%u\r\n", status, received);
    tiny_con_puts(out);
    tiny_con_puts(status == 0 ? "OK\r\n" : "no cable/peer: no answer\r\n");
    return status != 0;
}
