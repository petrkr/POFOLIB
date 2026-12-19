/* smartcable against a host peer (needs a MAME build with the smartcable
   expansion device). Prints READY, reads a mode key and an Enter, runs one
   scenario and prints result lines:
     s  open, send 8 B, close          -> "S o=<st> s=<st> c=<st>"
     r  open, receive (buf 16), close  -> "R o= r= n= c=" + "D <hex>"
        (r and c print OPEN and wait for one more key before receiving,
        so the peer is listening when the receive starts)
     x  smartcable_exchange            -> "X st= n=" + "D <hex>"
     c  receive into a 4 B buffer      -> "C o= r= n=" + "D <hex>" + "G <hex>"
     n  open, send (no peer), close    -> "N o= s= c=" */
#include "smartcable.h"
#include "tiny.h"

static unsigned char req[8] = { 0x50, 0x4F, 0x46, 0x4F, 0x00, 0xFF, 0x5A, 0xA5 };
static unsigned char rbuf[16];
static unsigned char xresp[16];
static unsigned char cbuf[4];
static unsigned char guard[8];
static unsigned int got;
static int st_o, st_r, st_c;
static char out[48];
static char *p;
static unsigned char *dp;
static unsigned int di, dn;

static int getkey()
{
#asm
    xor ah,ah
    int 0x16
#endasm
}

static void emit()
{
    tiny_con_puts(out);
    tiny_con_puts("\r\n");
}

/* "<tag> <hex of dp[0..dn)>" */
static void dump(tag)
char *tag;
{
    p = tiny_str_copy(out, tag);
    for (di = 0; di < dn; di++)
        p = tiny_put_hex2(p, dp[di]);
    *p = 0;
    emit();
}

int main()
{
    int key;

    tiny_con_puts("READY\r\n");
    key = getkey() & 0xFF;
    getkey();
    for (di = 0; di < 8; di++) guard[di] = 0xEE;
    got = 0;

    if (key == 's' || key == 'n') {
        st_o = smartcable_open();
        st_r = smartcable_send(req, 8);
        st_c = smartcable_close();
        tiny_fmt(out, "%s o=%d s=%d c=%d", key == 's' ? "S" : "N", st_o, st_r, st_c);
        emit();
    } else if (key == 'r') {
        st_o = smartcable_open();
        tiny_con_puts("OPEN\r\n");
        getkey(); getkey();
        st_r = smartcable_receive(rbuf, 16, &got);
        st_c = smartcable_close();
        tiny_fmt(out, "R o=%d r=%d n=%u c=%d", st_o, st_r, got, st_c);
        emit();
        dp = rbuf; dn = got; dump("D ");
    } else if (key == 'x') {
        st_r = smartcable_exchange(req, 8, xresp, 16, &got, 3);
        tiny_fmt(out, "X st=%d n=%u", st_r, got);
        emit();
        dp = xresp; dn = got; dump("D ");
    } else if (key == 'c') {
        st_o = smartcable_open();
        tiny_con_puts("OPEN\r\n");
        getkey(); getkey();
        st_r = smartcable_receive(cbuf, 4, &got);
        st_c = smartcable_close();
        tiny_fmt(out, "C o=%d r=%d n=%u c=%d", st_o, st_r, got, st_c);
        emit();
        dp = cbuf; dn = 4; dump("D ");
        dp = guard; dn = 8; dump("G ");
    }
    return 0;
}
