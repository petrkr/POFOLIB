/* SPDX-License-Identifier: MIT */
#include "pofo_gfx.h"

/* pofo_gfx_fill(x, y, width, height, mode): clips to the clip rectangle,
   then per row applies a left edge mask, whole middle bytes (REP STOSB
   for SET/CLR/PAT) and a right edge mask. mode: 0 CLR, 1 SET, 2 XOR,
   3 PAT (pattern byte of the row, see pofo_gfx_pattern), 4 COPY (the
   whole rectangle is the source: same as SET); values above 4 = COPY. Frame: locals
   at BP-2 .. BP-10. LY counts the absolute row while filling. */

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

#asm
    .text
    export _pofo_gfx_fill
_pofo_gfx_fill:
    push bp
    mov bp,sp
    sub sp,#10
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
.frow:
    cmp dl,#3
    jb .fnp
    mov ax,LY[bp]
    mov dh,[_pofo_gfx__pat]
    shr ax,#1
    jnc .fnp
    mov dh,[_pofo_gfx__pat+1]
.fnp:
    mov di,LROW[bp]
    test si,si
    jnz .fmulti
    mov al,bl
    and al,bh
    call .fapply
    jmp .fnext
.fmulti:
    mov al,bl
    call .fapply
    inc di
    mov cx,si
    dec cx
    jz .flast
    cmp dl,#2
    jb .fsimple
    je .fxor
    mov al,dh
    jmp .fstos
.fsimple:
    mov al,dl
    neg al
.fstos:
    rep
    stosb
    jmp .flast
.fxor:
    mov al,#$FF
.fxl:
    seg es
    xor [di],al
    inc di
    loop .fxl
.flast:
    mov al,bh
    call .fapply
.fnext:
    add LROW[bp],#30
    mov ax,LY[bp]
    inc ax
    mov LY[bp],ax
    mov ax,LH[bp]
    dec ax
    mov LH[bp],ax
    jnz .frow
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
! es:[di] op= al per mode in dl
.fapply:
    cmp dl,#1
    jb .fclr
    je .fset
    cmp dl,#3
    jae .fpat
    seg es
    xor [di],al
    ret
! pattern: new = old & ~mask | pattern byte (dh) & mask
.fpat:
    mov cl,dh
    and cl,al
    not al
    seg es
    and al,[di]
    or al,cl
    seg es
    mov [di],al
    ret
.fset:
    seg es
    or [di],al
    ret
.fclr:
    not al
    seg es
    and [di],al
    ret
#endasm
