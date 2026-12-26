/* Template for pofo_menu_show (MENU_DRAW 0) and pofo_menu_draw
   (MENU_DRAW 1): INT 60h/AH=0Fh with the box type fixed per function,
   DOUBLE = interactive, SINGLE = draw-only (see pofo_menu.h). Each .c
   defines MENU_DRAW and includes this file, so the two are separate
   archive members and a program pays only for the one it calls.

   (top_left, text, defaults, top_line, selected, rows)
   Arguments are read from the stack (top_left from AX under
   __FIRST_ARG_IN_AX__), so no static copies. AL = rows << 3 | type,
   CX = top_line:selected, DX = top_left, SI = text, ES:DI = defaults
   (ES = DS; a 0 pointer becomes DI = 0xFFFF = none). */

#if __FIRST_ARG_IN_AX__
#define MENU_TEXT 2
#define MENU_DEFAULTS 4
#define MENU_TOP_LINE 6
#define MENU_SELECTED 8
#define MENU_ROWS 10
#else
#define MENU_TEXT 4
#define MENU_DEFAULTS 6
#define MENU_TOP_LINE 8
#define MENU_SELECTED 10
#define MENU_ROWS 12
#endif

#asm
    .text
#if MENU_DRAW
    export _pofo_menu_draw
_pofo_menu_draw:
#else
    export _pofo_menu_show
_pofo_menu_show:
#endif
    mov bx,sp
#if __FIRST_ARG_IN_AX__
    mov dx,ax
#else
    mov dx,2[bx]
#endif
#if !__CALLER_SAVES__
    push si
    push di
#endif
    push es
    push ds
    pop es
    mov si,MENU_TEXT[bx]
    mov di,MENU_DEFAULTS[bx]
    test di,di
    jnz .menu_es
    dec di
.menu_es:
    mov al,MENU_ROWS[bx]
    mov cl,#3
    shl al,cl
    mov ch,MENU_TOP_LINE[bx]
    mov cl,MENU_SELECTED[bx]
#if !MENU_DRAW
    inc ax
#endif
    mov ah,#0x0F
    xor bx,bx
    int 0x60
    pop es
#if !__CALLER_SAVES__
    pop di
    pop si
#endif
    ret
#endasm
