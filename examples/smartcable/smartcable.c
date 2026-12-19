/* smartcable: one request/response round trip over the serial smart
   cable and a status report. Demonstrates smartcable_exchange (opens
   the port, sends with sync retries, waits, receives, closes).
   Modules: smartcable, tiny. Needs a peer, otherwise a non-zero
   status is printed. */
#include "smartcable.h"
#include "tiny.h"

static unsigned char request[4] = { 0x01, 0x02, 0x03, 0x04 };
static unsigned char response[16];
static char out[48];

int main()
{
    unsigned int received;
    int status;

    received = 0;
    status = smartcable_exchange(request, sizeof(request), response,
                                 sizeof(response), &received, 3);
    tiny_fmt(out, "status=%d received=%u\r\n", status, received);
    tiny_con_puts(out);
    return status != 0;
}
