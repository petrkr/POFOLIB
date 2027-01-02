/* Which registers do the raw ROM calls clobber? Each call is made with
   SI/DI/ES inputs and BP/DS/SS recorded; the result row is
   "<call>:<SI><DI><BP><DS><ES><SS>", '=' unchanged, '*' changed. For
   inputs that are real pointers SI/ES are compared with their input
   value. Both conventions (the raw INT wrappers read their arguments per
   __FIRST_ARG_IN_AX__). */
#include "t_util.h"

unsigned int p_si, p_di, p_bp, p_ds, p_es, p_ss, p_bp0, p_ds0, p_ss0;
unsigned int p_ax, p_bx, p_cx, p_dx, p_ax0;
extern probe60();
extern probe61();

#asm
! probe6x(ax, bx, cx, dx, si, di, es) -> results in p_* globals
_probe60:
    push bp
    mov bp,sp
    push si
    push di
    mov _p_bp0,bp
    mov _p_ds0,ds
    mov _p_ss0,ss
#if __FIRST_ARG_IN_AX__
    mov _p_ax0,ax
    mov ax,[bp+14]
    mov es,ax
    mov ax,_p_ax0
    mov bx,[bp+4]
    mov cx,[bp+6]
    mov dx,[bp+8]
    mov si,[bp+10]
    mov di,[bp+12]
#else
    mov ax,[bp+16]
    mov es,ax
    mov ax,[bp+4]
    mov bx,[bp+6]
    mov cx,[bp+8]
    mov dx,[bp+10]
    mov si,[bp+12]
    mov di,[bp+14]
#endif
    int 0x60
    mov _p_ax,ax
    mov _p_bx,bx
    mov _p_cx,cx
    mov _p_dx,dx
    mov _p_si,si
    mov _p_di,di
    mov _p_bp,bp
    mov _p_ds,ds
    mov _p_ss,ss
    mov ax,es
    mov _p_es,ax
    mov ax,ds
    mov es,ax
    pop di
    pop si
    pop bp
    ret
_probe61:
    push bp
    mov bp,sp
    push si
    push di
    mov _p_bp0,bp
    mov _p_ds0,ds
    mov _p_ss0,ss
#if __FIRST_ARG_IN_AX__
    mov _p_ax0,ax
    mov ax,[bp+14]
    mov es,ax
    mov ax,_p_ax0
    mov bx,[bp+4]
    mov cx,[bp+6]
    mov dx,[bp+8]
    mov si,[bp+10]
    mov di,[bp+12]
#else
    mov ax,[bp+16]
    mov es,ax
    mov ax,[bp+4]
    mov bx,[bp+6]
    mov cx,[bp+8]
    mov dx,[bp+10]
    mov si,[bp+12]
    mov di,[bp+14]
#endif
    int 0x61
    mov _p_ax,ax
    mov _p_bx,bx
    mov _p_cx,cx
    mov _p_dx,dx
    mov _p_si,si
    mov _p_di,di
    mov _p_bp,bp
    mov _p_ds,ds
    mov _p_ss,ss
    mov ax,es
    mov _p_es,ax
    mov ax,ds
    mov es,ax
    pop di
    pop si
    pop bp
    ret
#endasm

#include "probe_edit.h"

static char res[160];
static char *resp = res;
static unsigned int col;

unsigned char area[T_AREA_SIZE];
unsigned char sv[40];
char mtext[] = "Mnu\0One\0Two\0";
char dtext[] = "Title\0Hello\0";
char etext[] = "Err\0Oops\0";
unsigned int exit_keys[3] = { 0x000D, 0x001B, 0 };
char evalue[16];
unsigned int dseg;

/* intr: 0x60 or 0x61. si/di/es: input values that must be kept. */
static void flags(name, si, di, bp0, es, ssi, sdi, sbp, sds, ses, sss, ds0)
char *name;
unsigned int si, di, bp0, es, ssi, sdi, sbp, sds, ses, sss, ds0;
{
    resp = tiny_str_copy(resp, name);
    *resp++ = ':';
    *resp++ = ssi == si ? '=' : '*';
    *resp++ = sdi == di ? '=' : '*';
    *resp++ = sbp == bp0 ? '=' : '*';
    *resp++ = sds == ds0 ? '=' : '*';
    *resp++ = ses == es ? '=' : '*';
    *resp++ = sss == p_ss0 ? '=' : '*';
    if (++col % 3 == 0) { *resp++ = '\r'; *resp++ = '\n'; } else *resp++ = ' ';
    *resp = 0;
}

static void probe(name, intr, ax, bx, cx, dx, si, di, es)
char *name;
int intr;
unsigned int ax, bx, cx, dx, si, di, es;
{
    if (intr == 0x60)
        probe60(ax, bx, cx, dx, si, di, es);
    else
        probe61(ax, bx, cx, dx, si, di, es);
    flags(name, si, di, p_bp0, es, p_si, p_di, p_bp, p_ds, p_es, p_ss, p_ds0);
}

#define SENT_SI 0x5A51
#define SENT_DI 0xD1D1

int main()
{
    unsigned int s;

#asm
    mov ax,ds
    mov _dseg,ax
#endasm
    s = dseg;
    pofo_screen_save(T_AREA_TL, T_AREA_BR, area);

    probe("08s", 0x60, 0x0800, 0, POFO_COORD(6, 39), POFO_COORD(6, 30), (unsigned int)sv, SENT_DI, s);
    probe("08r", 0x60, 0x0802, 0, POFO_COORD(6, 39), POFO_COORD(6, 30), (unsigned int)sv, SENT_DI, s);
    probe("09", 0x60, 0x0900, 0, POFO_COORD(3, 8), POFO_COORD(1, 0), SENT_SI, SENT_DI, s);
    probe("10", 0x60, 0x1000, 0, 0, POFO_COORD(1, 2), (unsigned int)mtext, 0xFFFF, s);
    probe("12", 0x60, 0x1200, 0, 1, POFO_COORD(1, 2), (unsigned int)dtext, SENT_DI, s);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    probe("61F", 0x61, 0x0F01, 1, 0, 0, SENT_SI, SENT_DI, s);
    probe("61D", 0x61, 0x0D00, 0, 0, 0, SENT_SI, SENT_DI, s);
    probe("61E", 0x61, 0x0E00, 0, 0, 0, SENT_SI, SENT_DI, s);
    probe("61e", 0x61, 0x0E01, 0, 0, 1, SENT_SI, SENT_DI, s);
    probe("14", 0x60, 0x1400, 0, 1, POFO_COORD(1, 2), (unsigned int)etext, SENT_DI, s);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    probe("0F", 0x60, 0x0F01, 0, 0, POFO_COORD(1, 2), (unsigned int)mtext, 0xFFFF, s);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);
    /* line editor: lib code, SI = descriptor (compare with its own value) */
    evalue[0] = 0;
    probe_line_edit(POFO_COORD(2, 2), "Edit", "P:", evalue, 15, 30,
                    POFO_EDIT_MODE_CLEAR_ON_ENTRY, POFO_BOX_SINGLE, exit_keys);
    flags("01", pe_si, SENT_DI, pe_bp0, s, pe_si, pe_di, pe_bp, pe_ds, pe_es, pe_ss, s);
    pofo_screen_restore(T_AREA_TL, T_AREA_BR, area);

    pofo_screen_goto(POFO_COORD(1, 0));
    tiny_con_puts(res);
    return 0;
}
