/* / * % by powers of two as shifts, every sign and width, and addresses put together from sums and products */
#include <stdio.h>
#include <limits.h>
#define D(n, k) static int sd##n(int x) { return x / (k); } static int sm##n(int x) { return x % (k); } static long long ld##n(long long x) { return x / (k); } \
    static unsigned ud##n(unsigned x) { return x / (unsigned)(k); } static unsigned long long qd##n(unsigned long long x) { return x / (unsigned long long)(long long)(k); } \
    static int mu##n(int x) { return (int)((unsigned)x * (unsigned)(k)); } static long long ml##n(long long x) { return (long long)((unsigned long long)x * (unsigned long long)(long long)(k)); }
D(0, 2) D(1, 4) D(2, 1024) D(3, 1 << 30) D(4, -2) D(5, -8) D(6, -(1 << 30)) D(7, INT_MIN) D(8, 1) D(9, -1)
static long long big(long long x) { return x / (1ll << 40) + x % (1ll << 40) + x / -(1ll << 62) + x / LLONG_MIN + (long long)((unsigned long long)x * (1ll << 33)); }
static int mem(int *p) { *p /= 2; p[1] /= -4; p[2] *= 8; return *p + p[1] + p[2]; }
static double sum(double *a, int n, int w) { double s = 0; for (int y = 0; y < n; y++) for (int x = 1; x < w - 1; x++) s += a[y * w + x] * 2 - a[y * w + x - 1] - *(a + (y * w + x + 1)); return s; }
static long at(char *b, long i, long j) { long *p = (long *)(b + i * 8); short *q = (short *)(b + j * 2 + 6); return p[0] + p[j] + *(long *)(b + (i << 3) + 16) + *q + *(int *)(j * 4 + b); }
static int tri(int i, int j) { return (i + j) * (i + j + 1) / 2 + i + 1; }
int main(void) {
    int v[] = {0, 1, -1, 2, -2, 3, -3, 7, -7, 8, -8, 9, -9, 1023, -1023, 1024, -1025, INT_MAX, -INT_MAX, INT_MIN};
    #define R(n) for (int i = 0; i < 20; i++) { if (n != 9 || v[i] != INT_MIN) h = h * 31 + (unsigned)sd##n(v[i]), h = h * 31 + (unsigned)sm##n(v[i]); \
        long long l = (long long)v[i] * (i & 1 ? 1 : 1 << 20); h = h * 31 + (unsigned long long)ld##n(l); h = h * 31 + ud##n((unsigned)v[i]), h = h * 31 + qd##n((unsigned long long)l); \
        h = h * 31 + (unsigned)mu##n(v[i]), h = h * 31 + (unsigned long long)ml##n(l); } printf("%d %llx\n", n, h);
    unsigned long long h = 0;
    R(0) R(1) R(2) R(3) R(4) R(5) R(6) R(7) R(8) R(9)
    long long b[] = {0, 5, -5, 1ll << 41, -(1ll << 41) - 1, LLONG_MAX / (1ll << 34)}; for (int i = 0; i < 6; i++) printf("%lld ", big(b[i])); puts("");
    int m[3] = {-7, 9, -3}; printf("%d", mem(m)); printf(" %d %d %d\n", m[0], m[1], m[2]);
    double a[40]; for (int i = 0; i < 40; i++) a[i] = i * i % 17; printf("%g %g\n", sum(a, 4, 10), sum(a, 8, 5));
    long l[16]; for (int i = 0; i < 16; i++) l[i] = i * 1000003 + 7; printf("%ld %ld\n", at((char *)l, 2, 3), at((char *)l, 5, 1));
    printf("%d %d\n", tri(3, 4), tri(-9, 2));
    return 0;
}
