// volatile: every read and write in the source is made, in that order, none merged or moved out of a
// loop (by c2's passes, MIR's, or the C compiler after c2 -C); qualifiers through pointers, members,
// casts, typedefs and _Generic
// shape: twice has at least 2 mov      (two reads of *p, not one)
// shape: poll's inner loop has at least 4 instructions      (the flag read each time round)
#include <stdio.h>
#include <signal.h>

volatile sig_atomic_t got;
static void on_signal(int s) { (void)s; got = 1; }

int twice(volatile int *p) { return *p + *p; }
int poll(volatile int *flag, int limit) { int n = 0; while (!*flag && n < limit) n++; return n; }

typedef volatile unsigned char vbyte;
struct Regs { volatile int status; int plain; };

int main(void) {
    volatile int x = 20;
    printf("%d\n", twice(&x));
    int stop = 0;
    printf("%d\n", poll(&stop, 7));
    vbyte b = 200;
    struct Regs r = {3, 4};
    volatile struct Regs vr = {5, 6};
    int * volatile pv = (int *)&r.plain;
    printf("%d %d %d %d\n", b, r.status + *pv, vr.plain, (int)sizeof(volatile char));
    printf("%d\n", _Generic(x, int: 1, default: 2));   /* (an lvalue's qualifiers go: int) */
    signal(SIGINT, on_signal);
    raise(SIGINT);
    while (!got) { }                                   /* (set by the handler: read each time) */
    printf("signal %d\n", (int)got);
    return 0;
}
