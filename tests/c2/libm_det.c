// flags: -det
/* c2 -det: runtime/libm.c2's math functions give the same bits on every machine, OS and compiler (the JIT,
   the interpreter, c2 -C with gcc, clang or cl): this hash must be the same everywhere */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

static uint64_t rs = 88172645463325252ULL;
static uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static double uni(double a, double b) { return a + (b - a) * (double)(rnd() >> 11) * 0x1p-53; }
static uint64_t hs[8];
static void mix(int k, double v) { uint64_t u; memcpy(&u, &v, 8); hs[k] = (hs[k] ^ u) * 1099511628211ULL + 1; }

int main(void) {
    for (int i = 0; i < 1500; i++) {
        double a = uni(-20, 20), b = uni(0, 30), c = uni(-1, 1), d = uni(-1e6, 1e6), e = uni(1e-3, 700);
        mix(0, exp(a)); mix(0, exp2(a)); mix(0, expm1(a)); mix(0, exp(-e));
        mix(1, log(b)); mix(1, log2(b)); mix(1, log10(e)); mix(1, log1p(c));
        mix(2, pow(b, a)); mix(2, pow(-b, (double)(int)a)); mix(2, cbrt(d)); mix(2, hypot(a, d));
        mix(3, sin(d)); mix(3, cos(d)); mix(3, tan(a)); mix(3, sin(d * 1e290));
        mix(4, atan(a)); mix(4, atan2(a, c)); mix(4, asin(c)); mix(4, acos(c));
        mix(5, sinh(a)); mix(5, cosh(a)); mix(5, tanh(a)); mix(5, asinh(d)); mix(5, acosh(e + 1)); mix(5, atanh(c));
        mix(6, erf(a / 4)); mix(6, erfc(a)); mix(6, tgamma(a)); mix(6, lgamma(a));
        mix(7, sinf((float)a)); mix(7, powf((float)b, (float)c)); mix(7, expf((float)a)); mix(7, logf((float)b));
    }
    const char *what[] = {"exp", "log", "pow cbrt hypot", "sin cos tan", "atan asin acos", "hyperbolic", "erf gamma", "float"};
    for (int k = 0; k < 8; k++) printf("%-15s %016llx\n", what[k], (unsigned long long)hs[k]);
    union { double f; uint64_t u; } x;
    x.f = sin(6381956970095103 * 0x1p797);              /* the hardest argument to reduce */
    printf("sin(6381956970095103 * 2^797) = %016llx\n", (unsigned long long)x.u);
    return 0;
}
