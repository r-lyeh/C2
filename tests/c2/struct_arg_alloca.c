// a call that takes one struct by value (on the stack) and returns another (into an alloca): the alloca was moved
// between the argument and the call, and the function read its argument from the wrong place (3rd/mir-patches/0001).
// Wrong at -O2, when registers are short.  Found by the fuzzer
#include <stdio.h>
#include <stddef.h>
typedef struct { double m0[2]; unsigned short m1; long long m2[3]; float m3; unsigned short m4; } S0;
typedef struct { int m0, m1, m2[3]; signed m3 : 27, m4 : 4; int m5; } S1;
static volatile int zero = 0;
static float g2 = -3.25f;
static int g3 = -255;
static unsigned g4 = 10;
static unsigned short ga6[100], ga7[20] = {7, 8, 0, 5};
static double ga8[64] = {0, 1, 1e6, 0.1};
static S0 gs11 = {{0.1, -1}, 12, {1000, 17, 63}, 0.1f, 1000};
static S1 gs12 = {6, 31, {128, 0}, 15887, 0, 255};
static double fin(double d) { return d > 1e30 ? 1e30 : d < -1e30 ? -1e30 : d == d ? d : -3; }
static S0 f21(unsigned short *p0, double p1, S1 p2) {
    S0 rr = gs11;
    int n = zero + 64;
    for (size_t i = 0; i < (size_t)n; i += 3) {
        if ((float)p2.m2[0]) goto L1;
        g3 = 1;
    L1: ;
    }
    return rr;
}
static float f26(double p0, S1 p1, int d2) {
    { S0 t = f21(ga6 + 1, 18, p1); }
    int n = 11;
    for (size_t i = 0; i < (size_t)n; i++) {
        p0 *= fin((float)ga6[i] + ((int)~(unsigned)gs11.m4 + (!ga8[i] ? i : g4)));
        p0 = fin(p0);
    }
    return (float)fin(g2 / (int)((unsigned)(ga7[1] % 32) * (unsigned)g3));
}
int main(void) {
    for (int round = 0; round < 3; round++) printf("%.6g %d\n", f26(11, gs12, 5), g3);
    return 0;
}
