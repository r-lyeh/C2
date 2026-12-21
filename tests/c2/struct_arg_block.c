// a struct by value (on the stack) in a call that begins a block of its code, the test before it being a
// constant: with -g the compiler crashed (3rd/mir-patches/0006).  Found by the fuzzer
#include <stdio.h>
typedef struct { long long m0, m1, m2, m3, m4, m5; } S0;
static long long ga5[64];
static S0 gs6 = {4, 11, 8, 17, 4, -255};
static unsigned char f7(S0 p0) { return 0; }
static double f19(signed char p0, S0 p1) {
    unsigned a20[20] = {1};
    if (11 ? a20[(unsigned)f7(p1) % 20] : ga5[19]) { }
    return p1.m3;
}
int main(void) {
    for (int round = 0; round < 3; round++) printf("%g\n", f19(1, gs6));
    return 0;
}
