/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* pofo_gfx_flush(y0, y1): HD61830 ports 8011h (command) / 8010h (data).
   Rows are contiguous in both the buffer and the controller RAM, but the
   address and the write-data instruction (0Ch) are re-sent at the start
   of every row with interrupts disabled for that row only: the bytes of
   a row are then plain data writes (the controller repeats the last
   instruction and auto-increments the address), bit-reversed through a
   256 B table (XLAT). An interrupt handler touching the controller
   between rows cannot corrupt the stream. The diff path does the same
   for every span of changed bytes, which never crosses a row end. */

#if __FIRST_ARG_IN_AX__
#define A_Y1 4
#else
#define A_Y0 4
#define A_Y1 6
#endif

#asm
    .text
    export _pofo_gfx_flush
_pofo_gfx_flush:
    push bp
    mov bp,sp
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if !__FIRST_ARG_IN_AX__
    mov ax,A_Y0[bp]
#endif
    mov bx,A_Y1[bp]
    test ax,ax
    jge .gf_1
    xor ax,ax
.gf_1:
    cmp bx,#63
    jle .gf_2
    mov bx,#63
.gf_2:
    sub bx,ax                ! bx = rows - 1
    jl .gf_done
    inc bx
    mov di,bx                ! di = rows left
    mov dx,#30
    mul dx
    mov si,ax                ! si = offset of the first row
    mov ax,[_pofo_gfx__tgt]
    test ax,ax
    jz .gf_direct
    br .gf_diff
.gf_direct:
    mov bx,#_pofo_gfx__rev
    mov ax,#$B000
    mov es,ax
    cld
.gf_row:
    cli
    mov dx,#$8011
    mov al,#$0A
    out dx,al
    mov ax,si
    mov dx,#$8010
    out dx,al
    mov dx,#$8011
    mov al,#$0B
    out dx,al
    mov ax,si
    mov al,ah
    mov dx,#$8010
    out dx,al
    mov dx,#$8011
    mov al,#$0C
    out dx,al
    mov dx,#$8010
    mov cx,#30
.gf_byte:
    seg es
    lodsb
    xlat
    out dx,al
    loop .gf_byte
    sti
    dec di
    jnz .gf_row
.gf_done:
    push ds
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    mov sp,bp
    pop bp
    ret
! Diff flush: ax = target, si = front offset of the first row, di = rows.
! Rows are contiguous, so the range is one linear run of rows*30 bytes,
! scanned linearly; a span of changed bytes never crosses a row end
! (interrupts are enabled between spans).
! ds = es = B000h while scanning; the bit reverse table is read via SS.
.gf_diff:
    add ax,si                ! ax = back offset
    mov cx,di
    mov di,si                ! di = front offset
    mov si,ax                ! si = back offset
    mov ax,cx
    mov dx,#30
    mul dx
    mov cx,ax                ! cx = bytes to compare
    mov bx,#_pofo_gfx__rev
    push ds
    mov ax,#$B000
    mov ds,ax
    mov es,ax
    cld
.gf_scan:
    jcxz .gf_dend
    repe
    cmpsb
    je .gf_dend
    dec si
    dec di
    inc cx                   ! at the first differing byte
    push cx
    mov ax,di
    xor dx,dx
    mov cx,#30
    div cx
    mov ax,#30
    sub ax,dx                ! ax = bytes left in this row
    pop cx
    push ax
    cli
    mov ax,di
    mov dx,#$8011
    push ax
    mov al,#$0A
    out dx,al
    pop ax
    mov dx,#$8010
    out dx,al
    mov ax,di
    mov al,ah
    mov dx,#$8011
    push ax
    mov al,#$0B
    out dx,al
    pop ax
    mov dx,#$8010
    out dx,al
    mov dx,#$8011
    mov al,#$0C
    out dx,al
    mov dx,#$8010
    pop ax
    mov ah,al                ! ah = bytes left in the row
.gf_span:
    lodsb
    seg es
    cmp al,[di]
    je .gf_eq
    stosb
    seg ss
    xlat
    out dx,al
    dec cx
    jz .gf_send
    dec ah
    jnz .gf_span
.gf_send:
    sti
    br .gf_scan
.gf_eq:
    inc di
    dec cx
    sti
    br .gf_scan
.gf_dend:
    pop ds
    br .gf_done
#endasm
