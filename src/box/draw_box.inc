/* Template for pofo_draw_box (BOX_EX 0) and pofo_draw_box_ex (BOX_EX 1):
   INT 60h/AH=09h Draw Box. The plain variant fixes style = single line
   and page = 0. Each .c defines BOX_EX and includes this file, so the two
   are separate archive members and a program pays only for the one it
   calls.

   Arguments are read from the stack (top from AX under
   __FIRST_ARG_IN_AX__), so no static copies. AL = style, BH = page,
   CX = bottom-right, DX = top-left. SI/DI are untouched. */

#if __FIRST_ARG_IN_AX__
#define BOX_BOTTOM 2
#define BOX_STYLE 4
#define BOX_PAGE 6
#else
#define BOX_BOTTOM 4
#define BOX_STYLE 6
#define BOX_PAGE 8
#endif

#asm
    .text
#if BOX_EX
    export _pofo_draw_box_ex
_pofo_draw_box_ex:
#else
    export _pofo_draw_box
_pofo_draw_box:
#endif
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
    mov cx,BOX_BOTTOM[bx]
#if BOX_EX
    mov al,BOX_STYLE[bx]
    mov bh,BOX_PAGE[bx]
    mov ah,#9
#else
    mov ax,#0x0900
    xor bh,bh
#endif
    int 0x60
    ret
#endasm
