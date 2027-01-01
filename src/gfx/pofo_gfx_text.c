/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"
#include "pofo_gfx__int.h"

/* pofo_gfx_text(x, y, str, mode): transparent text in the current font,
   clipped to the clip rectangle. Assembler: the rows of the glyph inside
   the clip (r0..r1) and the column mask of the glyph are computed once
   per character; each glyph row is then one shifted 16-bit word applied
   to two adjacent VRAM bytes (SET: or, CLR: and-not, XOR: xor). Pixels
   outside the clip are masked to 0, so a word write that reaches a
   neighbouring byte (or the byte before the row) changes nothing.
   Characters entirely left of the clip are skipped, the first one right
   of it ends the string. Codes outside the font print '?' (or the first
   glyph). A glyph starting left of the screen addresses the byte before
   the row (offset -1 with target 0) through the 4 KB VRAM mirror at
   +1000h, so the word access never wraps around the segment. Frame: LX pen x, LW cell width, LR0 first row, LN row count,
   LROW VRAM offset of the first row, LF font, LC code, LH cell height. */

#if __FIRST_ARG_IN_AX__
#define A_Y 4
#define A_S 6
#define A_M 8
#else
#define A_X 4
#define A_Y 6
#define A_S 8
#define A_M 10
#endif
#define LX -2
#define LW -4
#define LR0 -6
#define LN -8
#define LROW -10
#define LF -12
#define LC -14
#define LH -16

#asm
    .text
    export _pofo_gfx_text
_pofo_gfx_text:
    push bp
    mov bp,sp
    sub sp,#16
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if !__FIRST_ARG_IN_AX__
    mov ax,A_X[bp]
#endif
    mov LX[bp],ax
    mov bx,[_pofo_gfx__fnt]
    test bx,bx
    jnz .tx_f
    br .tx_ret
.tx_f:
    mov LF[bp],bx
    xor ah,ah
    mov al,6[bx]
    mov LH[bp],ax            ! h
    mov al,5[bx]
    mov LW[bp],ax            ! w
! rows inside the clip: r0 = max(0, cy0 - y), r1 = min(h - 1, cy1 - y)
    mov bx,A_Y[bp]
    mov cx,[_pofo_gfx__cy0]
    sub cx,bx
    jge .tx_r0
    xor cx,cx
.tx_r0:
    mov LR0[bp],cx
    mov dx,[_pofo_gfx__cy1]
    sub dx,bx
    mov ax,LH[bp]
    dec ax
    cmp dx,ax
    jle .tx_r1
    mov dx,ax
.tx_r1:
    sub dx,cx
    jge .tx_rows
    br .tx_ret
.tx_rows:
    inc dx
    mov LN[bp],dx            ! row count
    mov ax,bx
    add ax,cx                ! absolute first row
    mov dx,#30
    mul dx
    add ax,[_pofo_gfx__tgt]
    mov LROW[bp],ax
    mov ax,#$B000
    mov es,ax
.tx_char:
    mov bx,A_S[bp]
    xor ah,ah
    mov al,[bx]
    test al,al
    jnz .tx_c
    br .tx_ret
.tx_c:
    inc bx
    mov A_S[bp],bx
    mov LC[bp],ax
    mov ax,LX[bp]
    cmp ax,[_pofo_gfx__cx1]
    jle .tx_c1
    br .tx_ret               ! right of the clip: nothing more to draw
.tx_c1:
    add ax,LW[bp]
    cmp ax,[_pofo_gfx__cx0]
    jg .tx_c2
    br .tx_next              ! left of the clip
.tx_c2:
    mov bx,LF[bp]
    mov ax,LC[bp]
    mov cl,7[bx]             ! first
    mov ch,8[bx]             ! last
    cmp al,cl
    jb .tx_q
    cmp al,ch
    jbe .tx_ok
.tx_q:
    mov al,#$3F
    cmp al,cl
    jb .tx_q2
    cmp al,ch
    jbe .tx_ok
.tx_q2:
    mov al,cl
.tx_ok:
    sub al,cl
    xor ah,ah
    mov cl,LH[bp]
    mul cl                   ! ax = (c - first) * h
    mov cl,4[bx]
    xor ch,ch
    add ax,cx
    add ax,bx
    add ax,LR0[bp]
    mov si,ax                ! glyph row r0
! bl = column mask: (FF >> lo) & (FF << (7 - hi)), lo = max(cx0 - x, 0),
! hi = min(cx1 - x, w - 1)
    mov ax,[_pofo_gfx__cx0]
    sub ax,LX[bp]
    jge .tx_lo
    xor ax,ax
.tx_lo:
    mov cl,al
    mov bl,#$FF
    shr bl,cl
    mov ax,[_pofo_gfx__cx1]
    sub ax,LX[bp]
    mov cx,LW[bp]
    dec cx
    cmp ax,cx
    jle .tx_hi
    mov ax,cx
.tx_hi:
    mov cl,#7
    sub cl,al
    mov al,#$FF
    shl al,cl
    and bl,al
! di = first row + x / 8, cl = x & 7
    mov ax,LX[bp]
    mov cl,#3
    sar ax,cl
    add ax,LROW[bp]
    mov di,ax
    cmp word LX[bp],#0
    jge .tx_nb
    add di,#$1000            ! byte before the row: VRAM mirror, see above
.tx_nb:
    mov cl,LX[bp]
    and cl,#7
    mov dh,LN[bp]
    mov dl,A_M[bp]
    cld
    cmp dl,#1
    jb .tx_clr
    je .tx_set
.tx_xor:
    lodsb
    and al,bl
    jz .tx_x1
    xor ah,ah
    ror ax,cl
    seg es
    xor [di],ax
.tx_x1:
    add di,#30
    dec dh
    jnz .tx_xor
    jmp .tx_next
.tx_set:
    lodsb
    and al,bl
    jz .tx_s1
    xor ah,ah
    ror ax,cl
    seg es
    or [di],ax
.tx_s1:
    add di,#30
    dec dh
    jnz .tx_set
    jmp .tx_next
.tx_clr:
    lodsb
    and al,bl
    jz .tx_c3
    xor ah,ah
    ror ax,cl
    not ax
    seg es
    and [di],ax
.tx_c3:
    add di,#30
    dec dh
    jnz .tx_clr
.tx_next:
    mov ax,LW[bp]
    add LX[bp],ax
    br .tx_char
.tx_ret:
    push ds
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    mov sp,bp
    pop bp
    ret
#endasm
