/* small functions with branches inlined before the optimizer runs, and paths that know a test's answer going straight there */
#include <stdio.h>
#include <string.h>
typedef struct { int v, tt; } T;
static int isfalse(const T *o) { return o->tt == 0 || (o->tt == 1 && o->v == 0); }
static int digit(int c) { return c >= '0' && c <= '9'; }
static int alpha(int c) { return (c | 32) >= 'a' && (c | 32) <= 'z'; }
static int clamp(int x, int lo, int hi) { if (x < lo) return lo; if (x > hi) return hi; return x; }
static int sign(long long x) { return x < 0 ? -1 : x > 0; }
static int count(const char *s, int c) { int n = 0; while (*s) n += *s++ == c; return n; }
static void bump(int *p, int by) { if (!p) return; *p += by; by = 0; *p += by; }
static unsigned char narrow(int x) { return x; }
static double pick(int k, double a, double b) { if (k & 1) return a; return b; }
static int calls; static int side(int r) { calls++; return r; }
static int even(int n); static int odd(int n) { return n == 0 ? 0 : even(n - 1); } static int even(int n) { return n == 0 ? 1 : odd(n - 1); }
static int later(int a, int b);
static int falses(const T *o, int n) { int k = 0; for (int i = 0; i < n; i++) if (isfalse(&o[i])) k++; else if (!isfalse(&o[i]) && o[i].v > 4) k += 100; return k; }
static int number(const char *s) { int n = 0; while (digit(*s)) n = n * 10 + *s++ - '0'; return n; }
static int words(const char *s) { int in = 0, n = 0; for (; *s; s++) { int a = alpha(*s) || digit(*s); if (a && !in) n++; in = a; } return n; }
static int flags(int a, int b) { int ok = 0; if (a > 3 && b < 7) ok = 1; if (ok) a += b; int r = ok ? 5 : a; if (!ok) r *= 2; return r + ok * 1000; }
static int chain(int a, int b, int c) { int t = a && b, u = t || c; if (u) { if (t) return 1; return 2; } return t + 3; }
static int state(const char *s) { int st = 0, n = 0; for (;;) { if (st == 0) { if (!*s) break; st = *s == '(' ? 1 : 0; n++; } else if (st == 1) { if (*s == ')') st = 2; else if (!*s) st = 3; } else if (st == 2) { st = 0; n += 10; continue; } else { n = -n; break; } if (*s) s++; } return n; }
static int wide(unsigned x) { int r = 1; if ((int)x == 0) r = 0; long long l = x; return r + (l == 0 ? 10 : l > 0x7fffffff ? 20 : 30); }
static int nan_(double a, double b) { int less = a < b, not_ = !(a < b), r = 0; if (less) r |= 1; if (not_) r |= 2; if (a >= b) r |= 4; return r; }
static int swit(int k) { int found = 0; switch (k) { case 1: found = 1; break; case 2: case 5: found = 2; break; default: break; } if (found) return found * 10; return -1; }
static int back(int n) { int first = 1, s = 0; again: if (first) { first = 0; s += 100; } s += n; if (--n > 0) goto again; return s; }
int main(void) {
    T t[5] = {{0, 0}, {0, 1}, {5, 1}, {0, 3}, {9, 4}};
    printf("%d %d %d\n", falses(t, 5), number("1234x"), words("ab 12,c3  -- z"));
    printf("%d %d %d\n", clamp(-5, 0, 9), clamp(5, 0, 9), clamp(50, 0, 9));
    printf("%d %d %d %d\n", sign(-1ll << 40), sign(0), sign(1ll << 40), count("banana", 'a'));
    int x = 3; bump(&x, 4); bump(NULL, 1); printf("%d %d %d\n", x, narrow(300), narrow(-1));
    printf("%g %g\n", pick(3, 1.5, 2.5), pick(2, 1.5, 2.5));
    if (side(0) && side(1)) puts("no"); if (side(1) || side(1)) printf("calls %d\n", calls);
    printf("%d %d %d\n", even(10), odd(7), even(7));
    printf("%d %d %d\n", flags(4, 5), flags(4, 9), flags(1, 1));
    for (int i = 0; i < 8; i++) printf("%d ", chain(i & 1, i & 2, i & 4)); puts("");
    printf("%d %d %d\n", state("a(b)c"), state("((x"), state(""));
    printf("%d %d %d\n", wide(0), wide(5), wide(0x80000000u));
    double z = 0; printf("%d %d %d\n", nan_(1, 2), nan_(2, 1), nan_(z / z, 1));
    for (int i = 0; i < 7; i++) printf("%d ", swit(i)); puts("");
    printf("%d %d %d\n", back(1), back(4), later(3, 4));
    return 0;
}
static int later(int a, int b) { return a > b ? a : b * 2; }
