#include "smartcable.h"
#include "smartcable_int.h"

/* open; send with up to SMARTCABLE_SYNC_RETRIES retries on a missed sync
   (500 ms apart); then wait 500 ms and receive, retrying up to
   receive_waits times on a missed sync; close (not after a failed open). */

#if __FIRST_ARG_IN_AX__
#define X_REQ -2
#define X_REQ_SIZE 4
#define X_RESP 6
#define X_RESP_SIZE 8
#define X_RECEIVED 10
#define X_WAITS 12
#define X_RETRIES -4
#else
#define X_REQ 4
#define X_REQ_SIZE 6
#define X_RESP 8
#define X_RESP_SIZE 10
#define X_RECEIVED 12
#define X_WAITS 14
#define X_RETRIES -2
#endif

#asm
    .text
    export _smartcable_exchange
_smartcable_exchange:
    push bp
    mov bp,sp
#if __FIRST_ARG_IN_AX__
    push ax
#endif
    mov ax,#SMARTCABLE_SYNC_RETRIES
    push ax
    mov ax,#0x3002
    call _smartcable__call0
    test ax,ax
    jnz sc_x_done
sc_x_send:
    mov dx,X_REQ[bp]
    mov cx,X_REQ_SIZE[bp]
    mov ax,#0x3000
    call _smartcable__call
    cmp ax,#SMARTCABLE_STATUS_SYNC_MISSED
    jne sc_x_sent
    dec word ptr X_RETRIES[bp]
    js sc_x_close
    mov ax,#0x3004
    call _smartcable__call0
    jmp sc_x_send
sc_x_sent:
    test ax,ax
    jnz sc_x_close
sc_x_recv:
    mov ax,#0x3004
    call _smartcable__call0
    mov dx,X_RESP[bp]
    mov cx,X_RESP_SIZE[bp]
    mov bx,X_RECEIVED[bp]
    call _smartcable__receive_r
    cmp ax,#SMARTCABLE_STATUS_SYNC_MISSED
    jne sc_x_close
    sub byte ptr X_WAITS[bp],#1
    jnc sc_x_recv
sc_x_close:
    push ax
    mov ax,#0x3003
    call _smartcable__call0
    pop ax
sc_x_done:
    mov sp,bp
    pop bp
    ret
#endasm
