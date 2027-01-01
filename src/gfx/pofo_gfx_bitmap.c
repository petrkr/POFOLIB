/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* pofo_gfx_bitmap(x, y, w, h, bits, mask, mode): draws a w x h bitmap, h rows
   of (w + 7) / 8 bytes (leftmost pixel = bit 7), clipped to the clip
   rectangle. bits 1 = dark; mask 1 = pixel drawn, 0 = keep what is
   there; mask 0 (null pointer) = every pixel. The mask rows follow the
   same layout. mode: the source pixels are the dark bits inside the
   mask: 0 CLR, 1 SET, 2 XOR, 3 PAT (pattern byte of the absolute row);
   4 COPY draws the dark and the light pixels inside the mask; values
   above 4 = COPY. Assembler, column by column: the
   clip word of a column (two destination bytes) and the shift are
   computed once, every row is then one word read-modify-write
   dst = dst & ~A | B (dst ^= ((dst ^ bits) & mask) for COPY) on the bytes shifted by (x & 7). Pixels
   outside the clip get mask 0, so an access that reaches a neighbouring
   byte (or the byte before the first row) changes nothing. Frame: LX x,
   LBPR bytes per row, LR0 first row, LN rows, LROW VRAM offset of the
   first row, LTM mask of the last byte of a row (width not a multiple of
   8), LWC clip word, LSB / LMB bits / mask pointer of the first row,
   LMS mask row stride (0 without mask: the mask is a constant FFh), LC
   column, LPX its first pixel, LRC rows left, LFF the constant mask FFh, LMD mode, LY0 / LY first / current absolute row. */

#if __FIRST_ARG_IN_AX__
#define A_Y 4
#define A_W 6
#define A_H 8
#define A_B 10
#define A_K 12
#define A_M 14
#else
#define A_X 4
#define A_Y 6
#define A_W 8
#define A_H 10
#define A_B 12
#define A_K 14
#define A_M 16
#endif
#define LX -2
#define LBPR -4
#define LR0 -6
#define LN -8
#define LROW -10
#define LTM -12
#define LWC -14
#define LWH -13
#define LSB -16
#define LMB -18
#define LMS -20
#define LC -22
#define LPX -24
#define LRC -26
#define LFF -28
#define LMD -30
#define LY0 -32
#define LY -34

#asm
    .text
    export _pofo_gfx_bitmap
_pofo_gfx_bitmap:
    push bp
    mov bp,sp
    sub sp,#34
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if !__FIRST_ARG_IN_AX__
    mov ax,A_X[bp]
#endif
    mov LX[bp],ax
    mov ax,A_W[bp]
    add ax,#7
    mov cl,#3
    shr ax,cl
    mov LBPR[bp],ax
! outside the clip horizontally: nothing
    mov ax,LX[bp]
    cmp ax,[_pofo_gfx__cx1]
    jle .bm_1
    br .bm_ret
.bm_1:
    add ax,A_W[bp]
    cmp ax,[_pofo_gfx__cx0]
    jg .bm_2
    br .bm_ret
.bm_2:
! rows inside the clip: r0 = max(0, cy0 - y), r1 = min(h - 1, cy1 - y)
    mov bx,A_Y[bp]
    mov cx,[_pofo_gfx__cy0]
    sub cx,bx
    jge .bm_3
    xor cx,cx
.bm_3:
    mov LR0[bp],cx
    mov dx,[_pofo_gfx__cy1]
    sub dx,bx
    mov ax,A_H[bp]
    dec ax
    cmp dx,ax
    jle .bm_4
    mov dx,ax
.bm_4:
    sub dx,cx
    jge .bm_5
    br .bm_ret
.bm_5:
    inc dx
    mov LN[bp],dx
    mov ax,bx
    add ax,cx
    mov dx,#30
    mul dx
    add ax,[_pofo_gfx__tgt]
    mov LROW[bp],ax
    mov ax,bx
    add ax,LR0[bp]
    mov LY0[bp],ax
    mov al,A_M[bp]
    mov LMD[bp],al
! bits / mask pointer of row r0
    mov ax,LR0[bp]
    mov dx,LBPR[bp]
    mul dx
    mov cx,ax
    mov ax,A_B[bp]
    add ax,cx
    mov LSB[bp],ax
    mov ax,A_K[bp]
    test ax,ax
    jz .bm_nomask
    add ax,cx
    mov LMB[bp],ax
    mov ax,LBPR[bp]
    mov LMS[bp],ax
    jmp .bm_m
.bm_nomask:
    mov al,#$FF
    mov LFF[bp],al
    lea ax,LFF[bp]
    mov LMB[bp],ax
    xor ax,ax
    mov LMS[bp],ax
.bm_m:
    mov ax,#$B000
    mov es,ax
    xor ax,ax
    mov LC[bp],ax
.bm_col:
    mov ax,LC[bp]
    cmp ax,LBPR[bp]
    jl .bm_c1
    br .bm_ret
.bm_c1:
    mov cl,#3
    shl ax,cl
    add ax,LX[bp]
    mov LPX[bp],ax           ! first pixel of the column
    cmp ax,[_pofo_gfx__cx1]
    jle .bm_c2
    br .bm_ret               ! right of the clip: done
.bm_c2:
    add ax,#8
    cmp ax,[_pofo_gfx__cx0]
    jg .bm_c3
    br .bm_nextc             ! left of the clip
.bm_c3:
    mov ax,LPX[bp]
    mov cl,#3
    sar ax,cl
    mov di,ax                ! destination byte index
    call .bm_cmk
    mov LWC[bp],al
    lea ax,1[di]
    call .bm_cmk
    mov LWH[bp],al
    mov al,#$FF
    mov LTM[bp],al
    mov ax,LC[bp]
    inc ax
    cmp ax,LBPR[bp]
    jne .bm_t1
    mov ax,A_W[bp]
    and al,#7
    jz .bm_t1
    mov cl,#8
    sub cl,al
    mov al,#$FF
    shl al,cl
    mov LTM[bp],al
.bm_t1:
    mov si,LSB[bp]
    add si,LC[bp]
    mov bx,LMB[bp]
    mov ax,LMS[bp]
    test ax,ax
    jz .bm_t2
    add bx,LC[bp]
.bm_t2:
    add di,LROW[bp]
    mov ax,LPX[bp]
    test ax,ax
    jge .bm_t3
    add di,#$1000            ! byte before the row: see the file comment
.bm_t3:
    mov cl,LPX[bp]
    and cl,#7
    mov ax,LN[bp]
    mov LRC[bp],ax
    mov ax,LY0[bp]
    mov LY[bp],ax
.bm_row:
    mov ch,[si]
    mov ah,[bx]
    and ah,LTM[bp]
    and ch,ah
    xor al,al
    shr ax,cl
    xchg al,ah
    and ax,LWC[bp]
    mov dx,ax                ! dx = mask word
    mov ah,ch
    xor al,al
    shr ax,cl
    xchg al,ah
    and ax,LWC[bp]           ! ax = S = bits word, dx = M
! new dst = dst & ~A | B: COPY A=M B=S, CLR A=S B=0, SET A=0 B=S,
! PAT A=S B=pattern & S; XOR: dst xor S
    mov ch,LMD[bp]
    cmp ch,#4
    jae .bm_ap
    cmp ch,#1
    jb .bm_cl
    je .bm_st
    cmp ch,#2
    jne .bm_pt
    seg es
    xor [di],ax
    jmp .bm_nx
.bm_pt:
    mov dx,ax
    mov ch,[_pofo_gfx__pat]
    test byte LY[bp],#1
    jz .bm_p0
    mov ch,[_pofo_gfx__pat+1]
.bm_p0:
    and al,ch
    and ah,ch
    jmp .bm_ap
.bm_cl:
    mov dx,ax
    xor ax,ax
    jmp .bm_ap
.bm_st:
    xor dx,dx
.bm_ap:
    not dx
    seg es
    and dx,[di]
    or dx,ax
    seg es
    mov [di],dx
.bm_nx:
    add di,#30
    inc word LY[bp]
    add si,LBPR[bp]
    add bx,LMS[bp]
    mov ax,LRC[bp]
    dec ax
    mov LRC[bp],ax
    jz .bm_nextc
    br .bm_row
.bm_nextc:
    mov ax,LC[bp]
    inc ax
    mov LC[bp],ax
    br .bm_col
.bm_ret:
    push ds
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    mov sp,bp
    pop bp
    ret
! in: ax = byte index of the destination (may be outside the screen);
! out: al = mask of the bits (pixels 8 * index ..) inside the clip
! rectangle; clobbers ah, cx, dx
.bm_cmk:
    mov cl,#3
    shl ax,cl
    mov dx,ax
    mov ax,[_pofo_gfx__cx0]
    sub ax,dx
    jge .bm_k1
    xor ax,ax
.bm_k1:
    mov cx,[_pofo_gfx__cx1]
    sub cx,dx
    cmp cx,#7
    jle .bm_k2
    mov cx,#7
.bm_k2:
    cmp ax,cx
    jg .bm_k3
    mov dl,cl
    mov cl,al
    mov al,#$FF
    shr al,cl
    mov ah,al
    mov cl,#7
    sub cl,dl
    mov al,#$FF
    shl al,cl
    and al,ah
    ret
.bm_k3:
    xor al,al
    ret
#endasm
