// counted loops, four rounds to a test (-O2): any trip count, <= and <, bigger steps, limits at the ends of
// the range, the counter after the loop, a do-while's first round, a limit the body changes; and
// floating-point constants kept in registers (by their bits: 0.0 and -0.0 are two)
// shape: copy has at most 2 bge      (one test out of the four rounds, one out of the loop: 3 before)
// shape: mix has at least 9 dmov     (its constants, made before the loop: 7 before)
#include <stdio.h>
#include <limits.h>
#include <string.h>

int a[64];
unsigned char src[64], dst[64];

__attribute__((noinline)) long sum_lt(long from, long n) { long s = 0, i; for (i = from; i < n; i++) s += a[i & 63]; return s * 1000 + (i & 1023); }
__attribute__((noinline)) long sum_le(long from, long n) { long s = 0, i; for (i = from; i <= n; i += 3) s += a[i & 63]; return s * 1000 + (i & 1023); }
__attribute__((noinline)) int count_to(int n) { int c = 0; for (int i = 0; i < n; i++) c += a[i] > 5; return c; }
__attribute__((noinline)) long once(long i, long n) { long r = 0; do { r++; i += 2; } while (i < n); return r * 100 + (i & 63); }
__attribute__((noinline)) int moving(int n) { int c = 0; for (long i = 0; i < n; i++) { c++; if (i == 3) n -= 4; } return c; }
__attribute__((noinline)) long high(long i) { long r = 0; for (; i < LONG_MAX - 1; i++) r++; return r; }
__attribute__((noinline)) long low(long n) { long r = 0; for (long i = LONG_MIN; i < n; i++) r++; return r; }
__attribute__((noinline)) void copy(unsigned char *d, const unsigned char *s, int n) { for (int i = 0; i < n; i++) d[i] = s[i]; }
__attribute__((noinline)) long skip(long n) { long s = 0; for (long i = 0; i < n; i++) { if (i % 3 == 0) continue; s += i; } return s; }

__attribute__((noinline)) double mix(double *v, int n) {
    double t = 0.5;
    for (int r = 0; r < 3; r++)
        for (int i = 0; i < n; i++) {
            v[i] = v[i] * 0.25 + 1.5;
            if (v[i] > 1.75) v[i] = v[i] - 0.125;
            t += v[i] * 0.25;
        }
    return t;
}
__attribute__((noinline)) int zeros(double *v, int n) {
    int neg = 0;
    for (int i = 0; i < n; i++) { v[i] = i & 1 ? -0.0 : 0.0; long long b; memcpy(&b, &v[i], 8); neg += b < 0; }
    return neg;
}
__attribute__((noinline)) double many(double x, int n) {        // more constants than registers
    double r = 0;
    for (int i = 0; i < n; i++)
        r += x * 1.1 + x * 1.2 + x * 1.3 + x * 1.4 + x * 1.5 + x * 1.6 + x * 1.7 + x * 1.8 + x * 1.9 + x * 2.1 + x * 2.2
           + x * 2.3 + x * 2.4 + x * 2.6 + x * 2.7 + x * 2.8 + x * 2.9 + x * 3.1;
    return r;
}

int main(void) {
    for (int i = 0; i < 64; i++) a[i] = i, src[i] = (unsigned char)(i * 7);
    for (int n = -2; n < 14; n++) printf("%ld %ld %d %ld %d %ld|", sum_lt(0, n), sum_le(-1, n), count_to(n < 0 ? 0 : n), once(0, n), moving(n), skip(n));
    printf("\n%ld %ld %ld %ld\n", high(LONG_MAX - 12), high(LONG_MAX), low(LONG_MIN + 6), low(LONG_MIN));
    printf("%ld %ld\n", sum_lt(LONG_MIN, LONG_MIN + 5), sum_lt(5, LONG_MIN));
    for (int n = 0; n < 12; n++) { memset(dst, 0, sizeof dst); copy(dst, src, n); int bad = 0; for (int i = 0; i < 64; i++) bad += dst[i] != (i < n ? src[i] : 0); printf("%d", bad); }
    double v[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    printf("\n%g", mix(v, 9));
    printf(" %d %g\n", zeros(v, 9), many(1.5, 7));
    return 0;
}
