/* what the optimizer makes of a comparison turned round (NaN: !(a < b) isn't a >= b), of x[i] += y as one
   instruction, of loops that count down, and of a static function called from one place */
#include <stdio.h>
#include <math.h>
#include <string.h>

/* -- comparisons, both ways, with NaN -- */
#define CMP(T, n, op) \
    __attribute__((noinline)) static int n(T a, T b) { if (a op b) return 1; return 2; } \
    __attribute__((noinline)) static int n##_sum(const T *p, T b, int m) { int k = 0; for (int i = 0; i < m; i++) { if (!(p[i] op b)) continue; k += i + 1; } return k; }
CMP(float, flt, <) CMP(float, fle, <=) CMP(float, fgt, >) CMP(float, fge, >=)
CMP(double, dlt, <) CMP(double, dle, <=) CMP(double, dgt, >) CMP(double, dge, >=)

/* -- memory op= x, every width -- */
#define RMW(T, n) __attribute__((noinline)) static void n(T *m, int i, T x) { \
    m[i] += x; m[i + 1] -= x; m[i + 2] &= x; m[i + 3] |= x; m[i + 4] ^= x; m[i + 5]++; m[i + 6]--; m[i + 7] = x + m[i + 7]; m[i + 8] = x - m[i + 8]; }
RMW(signed char, r8) RMW(unsigned char, ru8) RMW(short, r16) RMW(unsigned short, ru16) RMW(int, r32) RMW(unsigned, ru32) RMW(long long, r64) RMW(unsigned long long, ru64)
#define SHOW(T, n, x) do { T m[9] = {100, 100, 100, 100, 100, (T)-1, 0, 100, 100}; n(m, 0, (T)(x)); for (int i = 0; i < 9; i++) printf("%lld ", (long long)m[i]); puts(#n); } while (0)

__attribute__((noinline)) static int old_value(int *c, int i) { int was = c[i]; c[i] += 5; return was * 100 + c[i]; }
__attribute__((noinline)) static int moved(int *c, int *d) { int v = *c; *d = 7; *c = v + 1; return *c; }      /* c == d: 7 is lost */
__attribute__((noinline)) static int self(int *p, int i) { p[i] += i; i = p[i]; p[i & 3] += i; return i; }
static volatile int vol;

/* -- loops down -- */
__attribute__((noinline)) static int down(const int *a, int n) { int s = 0; for (int i = n - 1; i >= 0; i--) s = s * 3 + a[i]; return s; }
__attribute__((noinline)) static int down3(const int *a, int n) { int i, s = 0; for (i = n; i > 2; i -= 3) s += a[i - 1] - a[i - 2] * 2 + a[i - 3]; return s * 100 + i; }
__attribute__((noinline)) static int find(const int *a, int n, int x) { int i; for (i = n - 1; i >= 0; i--) if (a[i] == x) break; return i; }
__attribute__((noinline)) static int least(const int *a, int n) { int i = -2147483647 - 1 + n, k = 0; for (; i >= -2147483647; i--) k += a[k & 3]; return k; }

/* j goes on from one run of the inner loop to the next */
__attribute__((noinline)) static int carried(const int *a, int n, int *b) {
    int j = 0, k = 40;
    for (int x = 0; x < 7; x++) {
        int i = x;
        while (i < n) { b[j++] = a[i]; i += 7; }
        for (i = x; i > 0; i -= 2) b[k--] = i;
    }
    return k;                                          /* (j is read nowhere after) */
}

/* -- called once: with a loop, a goto out, a static, an array, itself, returns in the middle -- */
static int once_loop(const char *s, int c) { int n = 0; for (; *s; s++) { if (*s == '!') return -n; if (*s == c) n++; } return n; }
static int once_goto(int x) { static int calls; calls++; again: if (x > 100) { x -= 37; goto again; } if (x & 1) return x * 10 + calls; return x - calls; }
static int once_array(int k) { int t[8]; for (int i = 0; i < 8; i++) t[i] = i * k; int s = 0; for (int i = 7; i >= 0; i--) s = s * 2 + t[i]; return s; }
static int once_self(int n) { return n < 2 ? n : once_self(n - 1) + once_self(n - 2); }
static void once_out(int *a, int n) { for (int i = 0; i < n; i++) a[i] = a[i] * 2 + 1, n -= a[i] == 9; }
static int twice(int x) { x++; return x * x; }
#define CALL_TWICE(x) (twice(x) + twice(x + 1))

int main(void) {
    double d[4] = {1, 2, NAN, 0}; float f[4] = {1, 2, NAN, 0};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) printf("%d%d%d%d%d%d%d%d ", flt(f[i], f[j]), fle(f[i], f[j]), fgt(f[i], f[j]), fge(f[i], f[j]), dlt(d[i], d[j]), dle(d[i], d[j]), dgt(d[i], d[j]), dge(d[i], d[j]));
        printf("%d %d %d %d ", flt_sum(f, f[i], 4), fle_sum(f, f[i], 4), fgt_sum(f, f[i], 4), fge_sum(f, f[i], 4));
        printf("%d %d %d %d\n", dlt_sum(d, d[i], 4), dle_sum(d, d[i], 4), dgt_sum(d, d[i], 4), dge_sum(d, d[i], 4));
    }
    SHOW(signed char, r8, 77); SHOW(unsigned char, ru8, 200); SHOW(short, r16, 32700); SHOW(unsigned short, ru16, 65500);
    SHOW(int, r32, 123456); SHOW(unsigned, ru32, 4000000000u); SHOW(long long, r64, 1ll << 40); SHOW(unsigned long long, ru64, 5000000000ull);
    int c[4] = {1, 2, 3, 0};
    int a1 = old_value(c, 1), a2 = moved(c, c), a3 = moved(c, c + 1);
    printf("%d %d %d ", a1, a2, a3);
    int a4 = self(c, 2);
    printf("%d %d %d %d %d\n", a4, c[0], c[1], c[2], c[3]);
    for (int i = 0; i < 5; i++) vol += i;
    printf("%d\n", vol);

    int a[11] = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5};
    for (int n = 0; n <= 11; n++) printf("%d,%d,%d ", down(a, n), down3(a, n), find(a, n, 4));
    printf("%d %d %d\n", find(a, 11, 42), least(a, 9), least(a, 1));

    int o[41] = {0}, r = carried(a, 11, o);
    for (int i = 0; i < 41; i++) printf("%d ", o[i]);
    printf("%d\n", r);

    printf("%d ", once_loop("a banana, a map", 'a'));
    for (int i = 95; i < 99; i++) printf("%d ", once_goto(i * 7));
    printf("%d %d %d ", once_array(3), once_self(15), CALL_TWICE(4));
    once_out(a, 11);
    for (int i = 0; i < 11; i++) printf("%d ", a[i]);
    puts("once_self once_array");
    return 0;
}
