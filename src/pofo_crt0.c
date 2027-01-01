/* pofo_crt0: minimal .COM startup, linked first with -x in place of
   bcc's DOS startup. Required for -C-c programs: bcc's startup runs
   main() from a table walked through SI and needs SI intact after main
   returns, which -C-c code does not guarantee. Works for the default
   convention too. Not part of libpofo.a (see pofo.mk, VAR_CRT0).

   DOS enters a .COM at offset 0x100 (first byte of text) with all
   segment registers at the PSP. The data segment starts __segoff
   paragraphs after CS; DS = ES = SS are set to it, the stack runs down
   from its top (64 KiB at most, less if PSP:2 ends memory earlier) and
   the BSS (__edata..__end) is zeroed. main's return value (AL) is the
   exit code.

   This object also defines pofo__sig, the first object of the data
   segment, so DS:0 never holds a user object (0 stays a safe NULL):
   'P', POFO_VERSION_MAJOR, _MINOR, _PATCH (from pofo.h). A memory
   dump identifies the library version from it.

   ld86 links by reachability from _start when it is defined, so this
   object becomes the root and must come first on the link line. */

#include "pofo.h"

/* Must stay the only data object here, and initialized (not BSS). */
unsigned char pofo__sig[4] = {
    'P', POFO_VERSION_MAJOR, POFO_VERSION_MINOR, POFO_VERSION_PATCH
};

#asm
    .text
    export _start
_start:
    mov dx,cs
    add dx,#__segoff
    mov bx,[2]
    sub bx,dx
    cmp bx,#$1000
    jbe crt0_fits
    mov bx,#$1000
crt0_fits:
    mov cl,#4
    shl bx,cl
    dec bx
    dec bx
    mov ds,dx
    mov es,dx
    mov ss,dx
    mov sp,bx
    mov di,#__edata
    mov cx,#__end
    sub cx,di
    xor ax,ax
    cld
    rep
    stosb
    call _main
    mov ah,#$4C
    int $21
#endasm
