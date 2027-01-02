#ifndef SMARTCABLE_H
#define SMARTCABLE_H

/* Smart cable transfer over INT 61h/AH=30h. All functions return the
   ROM status: 0 = ok, SMARTCABLE_STATUS_SYNC_MISSED = no sync with the
   peer (retry after smartcable_wait_500ms), other non-zero = failure. */

/* Max send retries on a missed sync in smartcable_exchange. */
#define SMARTCABLE_SYNC_RETRIES 10
/* Status: peer did not answer the sync in time. */
#define SMARTCABLE_STATUS_SYNC_MISSED 6

/* smartcable_open(): opens the port. */
int smartcable_open();
/* smartcable_close(): closes the port. */
int smartcable_close();
/* smartcable_wait_500ms(): blocks for 500 ms. */
int smartcable_wait_500ms();
/* smartcable_send(buf, size): sends size bytes. */
int smartcable_send();
/* smartcable_receive(buf, size, &received): receives up to size bytes;
   *received (unsigned int) = byte count, clamped to size. *received is
   valid only when the status is 0. */
int smartcable_receive();
/* smartcable_exchange(req, req_size, resp, resp_size, &received, waits):
   open, send req (up to SMARTCABLE_SYNC_RETRIES retries on a missed
   sync), then receive into resp, waiting 500 ms and retrying up to
   waits times on a missed sync; close (not after a failed open).
   Returns the first failing status or 0. */
int smartcable_exchange();

#endif
