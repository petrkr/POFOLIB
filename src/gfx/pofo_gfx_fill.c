/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* pofo_gfx_fill(x, y, width, height, mode): clips to the clip rectangle,
   then per row applies a left edge mask, whole middle bytes (REP STOSW
   for SET/CLR/PAT, word XOR for XOR) and a right edge mask; a one-byte
   span has its own loops. Edges: new = old ^ ((old ^ v) & mask). mode:
   0 CLR, 1 SET, 2 XOR, 3 PAT (pattern byte of the row, see
   pofo_gfx_pattern), 4 COPY (the whole rectangle is the source: same as
   SET); values above 4 = COPY. Frame: locals at BP-2 .. BP-14. LY is the
   first absolute row (pattern parity), LSTEP the offset from the right
   edge byte to the next row, LMID the number of whole middle bytes. */

#if __FIRST_ARG_IN_AX__
#define A_Y 4
#define A_W 6
#define A_H 8
#define A_M 10
#else
#define A_X 4
#define A_Y 6
#define A_W 8
#define A_H 10
#define A_M 12
#endif
#define LX -2
#define LY -4
#define LW -6
#define LH -8
#define LROW -10
#define LSTEP -12
#define LMID -14

#asm
    .text
    export _pofo_gfx_fill
_pofo_gfx_fill:
    push bp
    mov bp,sp
    sub sp,#14
#if !__CALLER_SAVES__
    push si
    push di
#endif
#if !__FIRST_ARG_IN_AX__
    mov ax,A_X[bp]
#endif
    mov LX[bp],ax
    mov ax,A_Y[bp]
    mov LY[bp],ax
    mov ax,A_W[bp]
    mov LW[bp],ax
    mov ax,A_H[bp]
    mov LH[bp],ax
! clip to the clip rectangle (pofo_gfx_clip), x first: ax = x0, dx = x1
    mov ax,LX[bp]
    mov dx,ax
    add dx,LW[bp]
    dec dx
    cmp ax,[_pofo_gfx__cx0]
    jge .fx1
    mov ax,[_pofo_gfx__cx0]
.fx1:
    cmp dx,[_pofo_gfx__cx1]
    jle .fx2
    mov dx,[_pofo_gfx__cx1]
.fx2:
    sub dx,ax
    inc dx
    jg .fw3
    br .fdone
.fw3:
    mov LX[bp],ax
    mov LW[bp],dx
! clip y
    mov ax,LY[bp]
    mov dx,ax
    add dx,LH[bp]
    dec dx
    cmp ax,[_pofo_gfx__cy0]
    jge .fy1
    mov ax,[_pofo_gfx__cy0]
.fy1:
    cmp dx,[_pofo_gfx__cy1]
    jle .fy2
    mov dx,[_pofo_gfx__cy1]
.fy2:
    sub dx,ax
    inc dx
    jg .fh3
    br .fdone
.fh3:
    mov LY[bp],ax
    mov LH[bp],dx
! first byte of the first row: y*30 + x/8
    mov ax,LY[bp]
    mov dx,#30
    mul dx
    mov LROW[bp],ax
    mov ax,LX[bp]
    mov bx,ax
    mov cl,#3
    shr ax,cl
    add LROW[bp],ax
    mov ax,[_pofo_gfx__tgt]
    add LROW[bp],ax
! si = last byte index - first byte index; dx = last pixel x
    mov ax,bx
    add ax,LW[bp]
    dec ax
    mov dx,ax
    shr ax,cl
    mov si,ax
    mov ax,bx
    shr ax,cl
    sub si,ax
! right mask = 0xFF << (7 - (x1 & 7)) -> dh, left mask = 0xFF >> (x & 7) -> bl
    mov cl,dl
    and cl,#7
    mov al,#7
    sub al,cl
    mov cl,al
    mov al,#$FF
    shl al,cl
    mov dh,al
    mov cl,bl
    and cl,#7
    mov al,#$FF
    shr al,cl
    mov bl,al
    mov bh,dh
    mov dl,A_M[bp]
    cmp dl,#4
    jb .fmd
    mov dl,#1                ! COPY (and invalid modes) = SET
.fmd:
    mov ax,#$B000
    mov es,ax
    cld
    mov di,LROW[bp]
    cmp dl,#2
    je .fxor
    ja .fpat
    neg dl                   ! CLR 0, SET FF
    mov dh,dl
    jmp .fgo
.fpat:
    mov dl,[_pofo_gfx__pat]
    mov dh,[_pofo_gfx__pat+1]
    test byte LY[bp],#1
    jz .fgo
    xchg dl,dh               ! dl = pattern byte of the current row
.fgo:
    test si,si
    jnz .fsm
    and bl,bh                ! one byte: one mask
    mov si,LH[bp]
.fs1:
    mov al,dl
    seg es
    xor al,[di]
    and al,bl
    seg es
    xor [di],al              ! new = old & ~m | v & m
    add di,#30
    xchg dl,dh
    dec si
    jnz .fs1
    br .fdone
.fsm:
    mov ax,#30
    sub ax,si
    mov LSTEP[bp],ax         ! right edge byte -> next row
    dec si
    mov LMID[bp],si          ! whole middle bytes
    mov si,LH[bp]
.fsrow:
    mov al,dl
    seg es
    xor al,[di]
    and al,bl
    seg es
    xor [di],al
    inc di
    mov cx,LMID[bp]
    mov al,dl
    mov ah,dl
    shr cx,#1
    rep
    stosw
    jnc .fsr
    stosb
.fsr:
    mov al,dl
    seg es
    xor al,[di]
    and al,bh
    seg es
    xor [di],al
    add di,LSTEP[bp]
    xchg dl,dh
    dec si
    jnz .fsrow
.fdone:
    push ds
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    mov sp,bp
    pop bp
    ret
.fxor:
    test si,si
    jnz .fxm
    and bl,bh
    mov si,LH[bp]
.fu1:
    seg es
    xor [di],bl
    add di,#30
    dec si
    jnz .fu1
    br .fdone
.fxm:
    mov ax,#30
    sub ax,si
    mov LSTEP[bp],ax
    dec si
    mov LMID[bp],si
    mov si,LH[bp]
    mov ax,#$FFFF
.fxrow:
    seg es
    xor [di],bl
    inc di
    mov cx,LMID[bp]
    shr cx,#1
    jnc .fxw
    seg es
    xor [di],al
    inc di
.fxw:
    jcxz .fxr
.fxl:
    seg es
    xor [di],ax
    inc di
    inc di
    loop .fxl
.fxr:
    seg es
    xor [di],bh
    add di,LSTEP[bp]
    dec si
    jnz .fxrow
    br .fdone
#endasm
