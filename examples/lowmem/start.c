/* start.c: minimal .COM startup replacing libdos's crt0 (see README.md).
   It must be the first object on the link line: DOS enters a .COM at
   offset 0x100, the first byte of the text segment. Defining _start
   also makes it the root ld86 follows (ld86 drops objects nothing
   reachable refers to). */

#asm
    .text
    export _start
_start:
    mov bx,[2]              ! PSP:2 = first paragraph past our memory
    mov dx,cs
    add dx,#__segoff        ! data segment = CS + text size in paragraphs
    sub bx,dx               ! paragraphs available for data + stack
    cmp bx,#$1000
    jbe start_stack_fits
    mov bx,#$1000           ! cap at 64K
start_stack_fits:
    mov cl,#4
    shl bx,cl
    dec bx
    dec bx                  ! SP = top of the segment, word aligned
    mov ds,dx
    mov es,dx
    mov ss,dx
    mov sp,bx
    mov di,#__edata         ! zero BSS (__edata..__end)
    mov cx,#__end
    sub cx,di
    xor ax,ax
    cld
    rep
    stosb
    call _main
    mov ax,#$4C00           ! exit(0); main's return value is ignored
    int $21
#endasm
