/* a loop's end copied to where its test fails (sieve), and what isn't: long ends, node = node->next; sqrt without errno */
#include <stdio.h>
#include <string.h>
#include <math.h>
typedef struct N { int v; struct N *next; } N;
static int sieve(int n) { static char f[1001]; int count = 0; memset(f, 1, sizeof f); for (long i = 2; i <= n; i++) if (f[i]) { for (long k = i + i; k <= n; k += i) f[k] = 0; count++; } return count; }
static int two(const int *a, int n) { int s = 0; for (int i = 0; i < n; i++) { if (a[i] & 1) { if (a[i] > 5) { for (int j = 0; j < 3; j++) s += a[i] ^ j; } else if (a[i] < 0) { s -= a[i] * 3; s ^= i; s += 7; } } } return s; }
static int conts(const int *a, int n, int *last) { int s = 0, i = 0; do { if (a[i] == 0) continue; if (a[i] == 99) break; s = s * 3 + a[i]; s ^= s >> 3; s += 5; *last = i; } while (++i < n); return s * 10 + (i == n); }
static int nested(int n) { int s = 0; for (int i = 0; i < n; i++) { if (i % 3 == 0) { for (int j = 0; j < i; j++) { if ((i ^ j) & 2) { s += i * j; s ^= j; s++; s = s * 3 & 0xffff; } } s += 2; s ^= 1; s++; } } return s; }
static int down(unsigned n) { int s = 0; while (n) { if (n & 4) { s += n; s = s * 2 & 0xffff; s ^= 9; s--; } n -= n & 1 ? 1 : 2; } return s; }
static int steps(int a, int b, int c) { int s = 0; for (int i = a, j = 0; i < b; i += c, j += 2, s += j) { if ((i & 3) == 1) { s ^= i; s = s % 1000 * 5; s -= j; s ^= 77; } } return s; }
static int list(const N *p, int x) { int k = 0; while (p) { if (p->v != x) { k += p->v; k ^= 3; k *= 2; k++; } p = p->next; } return k; }
static double len(double x, double y) { return sqrt(x * x + y * y); }
static float lenf(float x, float y) { return sqrtf(x * x + y * y); }
int main(void) {
    int a[] = {1, 0, 7, -3, 4, 9, 0, 11, -5, 2}, b[] = {0, 0, 3, 99, 4}, last = -1;
    printf("%d %d %d\n", sieve(1000), sieve(2), sieve(30));
    printf("%d %d %d\n", two(a, 10), two(a, 1), two(a, 0));
    int r = conts(a, 10, &last); printf("%d %d", r, last); r = conts(b, 5, &last); printf(" %d %d", r, last); r = conts(b, 1, &last); printf(" %d %d\n", r, last);
    printf("%d %d %d %d\n", nested(20), nested(1), down(37), down(0));
    printf("%d %d %d\n", steps(0, 50, 3), steps(5, 5, 1), steps(-9, 9, 1));
    N n[5]; for (int i = 0; i < 5; i++) n[i].v = i * 7 % 5, n[i].next = i < 4 ? &n[i + 1] : NULL;
    printf("%d %d %d\n", list(n, 2), list(n, 9), list(NULL, 1));
    double nan_ = sqrt(-1.0); printf("%g %g %g %d %g\n", len(3, 4), lenf(6, 8), sqrt(2.0) * sqrt(0.0), nan_ != nan_, sqrt(HUGE_VAL));
    return 0;
}
