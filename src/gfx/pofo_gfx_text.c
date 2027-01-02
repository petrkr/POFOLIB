/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"
#include "pofo_gfx__int.h"

/* pofo_gfx_text(x, y, str, mode): text in the current font, clipped to
   the clip rectangle. The source pixels are the glyph pixels: mode 0 CLR,
   1 SET, 2 XOR, 3 PAT (pattern byte of the absolute row, the same in both
   bytes of a word: the pattern is byte-aligned), 4 COPY (opaque: the
   whole cell is written, glyph dark, rest light); values above 4 = COPY.
   Assembler: the rows of the glyph inside the clip (r0..r1) and the
   column mask of the glyph are computed once per character; each glyph
   row is then one shifted 16-bit word applied to two adjacent VRAM bytes
   by a loop of its own for each mode (CLR and SET and XOR: one read-
   modify-write instruction; PAT and COPY: dst & ~A | B). Pixels outside
   the clip are masked to 0, so a word write that reaches a neighbouring
   byte (or the byte before the row) changes nothing.
   Characters entirely left of the clip are skipped, the first one right
   of it ends the string. Codes outside the font print '?' (or the first
   glyph). A glyph starting left of the screen addresses the byte before
   the row (offset -1 with target 0) through the 4 KB VRAM mirror at
   +1000h, so the word access never wraps around the segment.
   Row loops: SI glyph row, DI VRAM, BL column mask (BH = 0), CL x & 7,
   CH rows left. Frame: LX pen x, LW cell width, LN row count, LROW VRAM
   offset of the first row, LFL first | last << 8 code of the font, LBASE
   glyph row r0 of the first code (+ index * h), LH cell height, LYA first
   absolute row, LP pattern word of the current row (PAT) or ~cell mask
   (COPY), LQ pattern word of the other row, LFULL mask of a whole
   cell. */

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
#define LN -6
#define LROW -8
#define LFL -10
#define LBASE -12
#define LH -14
#define LYA -16
#define LP -18
#define LQ -20
#define LFULL -22

#asm
    .text
    export _pofo_gfx_text
_pofo_gfx_text:
    push bp
    mov bp,sp
    sub sp,#22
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
    mov LYA[bp],ax
! LFL first | last << 8; LBASE = glyph row r0 of the first code (+ index * h)
    mov bx,[_pofo_gfx__fnt]
    xor dx,dx
    mov dl,4[bx]
    add dx,bx
    add dx,cx
    mov LBASE[bp],dx
    mov dx,7[bx]
    mov LFL[bp],dx
    mov dx,ax
    mov cl,#5
    shl ax,cl
    shl dx,#1
    sub ax,dx                ! 30 * row
    add ax,[_pofo_gfx__tgt]
    mov LROW[bp],ax
! LFULL: column mask of a whole cell, FF << (8 - w)
    mov cl,#8
    sub cl,LW[bp]
    mov al,#$FF
    shl al,cl
    mov LFULL[bp],al
    mov ax,#$B000
    mov es,ax
    cld
.tx_char:
    mov bx,A_S[bp]
    mov al,[bx]
    test al,al
    jnz .tx_c
    br .tx_ret
.tx_c:
    inc bx
    mov A_S[bp],bx
    mov cx,LFL[bp]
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
    mul cl                   ! ax = index * h
    add ax,LBASE[bp]
    mov si,ax                ! glyph row r0
    mov dx,LX[bp]            ! dx = x
    mov bx,dx
    add bx,LW[bp]
    dec bx                   ! bx = x + w - 1
! bl = column mask: a whole cell, or (FF >> lo) & (FF << (7 - hi)),
! lo = max(cx0 - x, 0), hi = min(cx1, x + w - 1) - x
    cmp dx,[_pofo_gfx__cx0]
    jl .tx_pm
    cmp bx,[_pofo_gfx__cx1]
    jg .tx_pm
    mov bl,LFULL[bp]
    jmp .tx_mk
.tx_pm:
    cmp dx,[_pofo_gfx__cx1]
    jle .tx_c1
    br .tx_ret               ! right of the clip: nothing more to draw
.tx_c1:
    cmp bx,[_pofo_gfx__cx0]
    jge .tx_c2
    br .tx_next              ! left of the clip
.tx_c2:
    mov ax,[_pofo_gfx__cx0]
    sub ax,dx
    jge .tx_lo
    xor ax,ax
.tx_lo:
    mov cl,al
    mov al,#$FF
    shr al,cl
    mov ah,al
    mov cx,[_pofo_gfx__cx1]
    cmp cx,bx
    jle .tx_hi
    mov cx,bx
.tx_hi:
    sub cx,dx
    neg cl
    add cl,#7
    mov al,#$FF
    shl al,cl
    and al,ah
    mov bl,al
.tx_mk:
    xor bh,bh
! di = first row + x / 8, cl = x & 7
    mov ax,dx
    mov cl,#3
    sar ax,cl
    add ax,LROW[bp]
    mov di,ax
    test dx,dx
    jge .tx_nb
    add di,#$1000            ! byte before the row: VRAM mirror, see above
.tx_nb:
    mov cl,dl
    and cl,#7
    mov ch,LN[bp]
! row: ax = source word S (glyph & column mask, shifted); new dst =
! dst & ~A | B with CLR A=S B=0, SET A=0 B=S, PAT A=S B=pattern & S,
! COPY A=M (cell columns) B=S; XOR: dst xor S
    mov al,A_M[bp]
    cmp al,#1
    jb .tx_mc
    je .tx_ms
    cmp al,#3
    jb .tx_mx
    je .tx_mp
    mov al,bl                ! COPY: A = M
    xor ah,ah
    ror ax,cl
    not ax
    mov LP[bp],ax
.tx_rcp:
    lodsb
    and ax,bx
    ror ax,cl
    mov dx,LP[bp]
    seg es
    and dx,[di]
    or dx,ax
    seg es
    mov [di],dx
    add di,#30
    dec ch
    jnz .tx_rcp
    br .tx_next
.tx_mc:
    lodsb
    and ax,bx
    ror ax,cl
    not ax
    seg es
    and [di],ax
    add di,#30
    dec ch
    jnz .tx_mc
    br .tx_next
.tx_ms:
    lodsb
    and ax,bx
    ror ax,cl
    seg es
    or [di],ax
    add di,#30
    dec ch
    jnz .tx_ms
    br .tx_next
.tx_mx:
    lodsb
    and ax,bx
    ror ax,cl
    seg es
    xor [di],ax
    add di,#30
    dec ch
    jnz .tx_mx
    br .tx_next
.tx_mp:
    mov al,[_pofo_gfx__pat]
    mov ah,[_pofo_gfx__pat+1]
    test byte LYA[bp],#1
    jz .tx_p0
    xchg al,ah               ! al = pattern byte of the current row
.tx_p0:
    mov dl,ah
    mov dh,ah
    mov ah,al
    mov LP[bp],ax
    mov LQ[bp],dx
.tx_rpt:
    lodsb
    and ax,bx
    ror ax,cl
    mov dx,ax
    and ax,LP[bp]            ! B = pattern & S
    not dx
    seg es
    and dx,[di]
    or dx,ax
    seg es
    mov [di],dx
    add di,#30
    mov ax,LP[bp]
    xchg ax,LQ[bp]
    mov LP[bp],ax
    dec ch
    jnz .tx_rpt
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
