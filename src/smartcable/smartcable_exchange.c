#include "smartcable.h"

int smartcable_exchange(request, request_size, response, response_size, received,
                        receive_waits)
unsigned char *request;
unsigned int request_size;
unsigned char *response;
unsigned int response_size;
unsigned int *received;
unsigned char receive_waits;
{
    int status;
    int retries;

    status = smartcable_open();
    if (status != 0)
        return status;

    retries = SMARTCABLE_SYNC_RETRIES;
    do {
        status = smartcable_send(request, request_size);
        if (status != SMARTCABLE_STATUS_SYNC_MISSED)
            break;
        if (retries-- == 0)
            break;
        smartcable_wait_500ms();
    } while (1);

    if (status == 0) {
        do {
            smartcable_wait_500ms();
            status = smartcable_receive(response, response_size, received);
        } while (status == SMARTCABLE_STATUS_SYNC_MISSED && receive_waits-- != 0);
    }

    smartcable_close();
    return status;
}
