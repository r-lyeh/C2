// a 64-bit integer to float is rounded once: through a double it would be rounded twice, and 0xffffff7fffffffff,
// just under a middle, would go up to it and then away.  Found by the fuzzer.  Constants, variables, long long too
#include <stdio.h>
#include <string.h>
static unsigned bits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }
static unsigned long long u[] = {0xffffff7fffffffffull, 0xffffff8000000000ull, 0xffffffffffffffffull, 0x8000008000000001ull, 0x8000008000000000ull,
    0x8000000000000000ull, 0x7fffffbfffffffffull, 0x4000004000000001ull, 0x0100000100000001ull, 16777217, 16777219, 5, 0};
static long long s[] = {-0x4000004000000001ll, 0x4000004000000001ll, 0x7fffffbfffffffffll, -0x7fffffbfffffffffll, -0x7fffffffffffffffll - 1, -16777217, -3};
float ret(unsigned long long x) { return x; }
void take(float a, float b) { printf("%08x %08x\n", bits(a), bits(b)); }
int main(void) {
    for (int i = 0; i < sizeof u / sizeof *u; i++) { float f = u[i]; f += 0; printf("%08x %08x\n", bits(f), bits(ret(u[i]))); }
    for (int i = 0; i < sizeof s / sizeof *s; i++) { float f = s[i]; printf("%08x\n", bits(f)); }
    take(0xffffff7fffffffffull, 0x4000004000000001ll);
    float c = (float)0x8000008000000001ull, d = -0x4000004000000001ll; static float e = 0xffffff7fffffffffull, g = 0x7fffffbfffffffffll;
    printf("%08x %08x %08x %08x\n", bits(c), bits(d), bits(e), bits(g));
    float acc = 1; acc += u[0]; acc *= 1; printf("%08x\n", bits(acc));
    return 0;
}
