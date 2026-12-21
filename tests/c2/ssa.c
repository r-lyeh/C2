// what the optimizer (-O2: SSA form) must keep right: values that swap in a loop, a jump into the middle of
// one, code no one reaches, a store and a load of the same place, stores no one reads, a value used on one side
// of a branch only
// shape: forward under 12 instructions
#include <stdio.h>
#include <string.h>

/* two values swapped each time round: the copies at the loop's end happen at once */
int swaps(int n) { int a = 1, b = 2, c = 3; while (n-- > 0) { int t = a; a = b; b = c; c = t; } return a * 100 + b * 10 + c; }
unsigned gcd(unsigned a, unsigned b) { while (b) { unsigned t = a % b; a = b; b = t; } return a; }
long fibs(int n) { long a = 0, b = 1; for (int i = 0; i < n; i++) { long t = a + b; a = b; b = t; } return a; }
/* a loop with two ways in */
void duff(char *to, const char *from, int count) {
    int n = (count + 7) / 8;
    switch (count % 8) {
    case 0: do { *to++ = *from++;
    case 7: *to++ = *from++;
    case 6: *to++ = *from++;
    case 5: *to++ = *from++;
    case 4: *to++ = *from++;
    case 3: *to++ = *from++;
    case 2: *to++ = *from++;
    case 1: *to++ = *from++;
            } while (--n > 0);
    }
}
int into(int k) { int s = 0, i = 0; if (k & 1) goto mid; top: s += i; mid: s += 10; if (++i < k) goto top; return s; }
/* no end is reached; and one that is, past code that isn't */
int spin(int n) { for (;;) { if (n > 100) return n; n = n * 2 + 1; } }
int dead(int n) { if (0) { n = 7; while (n) n--; } if (sizeof(int) == 4) return n + 1; n = n * 5; return n; }
/* *p may be q's: nothing kept over the store */
int alias(int *p, int *q) { int a = *q; *p = a + 1; return *q + a; }
int alias_in(int *p, int n) { int s = 0; for (int i = 0; i < n; i++) { s += p[0]; p[i & 1] += i; } return s; }
struct P { int x, y; char tag[8]; };
int forward(int a, int b) { struct P p; p.x = a; p.y = b; p.x += p.y; return p.x * p.y; }
int partial(int v) { union { int i; unsigned char c[4]; } u; u.i = v; u.c[1] = 0; return u.i; }
int never(int n) { int a[8]; for (int i = 0; i < 8; i++) a[i] = n + i; return n; }
int one_side(int a, int b, int which) { int x = a * b + 7, y = a / (b | 1); if (which) return x; return y - 1; }
/* the old x is still wanted after x + 1 */
int later(const int *p, int n) { int s = 0; while (n--) { int v = *p++; s = s * 3 + v + n; } return s; }
int post(int n) { int s = 0, i = n; while (i--) s = s * 2 + i; return s + i; }
double mixed(double x, int n) { double k = 0.5, s = 0; for (int i = 0; i < n; i++) { s += k * x; k = k * 0.5 + i; } return s; }
int nested(int n) { int s = 0; for (int i = 0; i < n; i++) for (int j = i; j < n; j++) { int k = i * n; if (j & 1) continue; s += k + j; if (s > 5000) break; } return s; }
int main(void) {
    char to[40] = "", from[] = "the quick brown fox jumps over it";
    for (int i = 0; i < 5; i++) printf("%d ", swaps(i));
    printf("%u %ld\n", gcd(1071, 462), fibs(50));
    for (int n = 1; n < 34; n += 4) { memset(to, 0, sizeof to); duff(to, from, n); printf("%zu%c ", strlen(to), to[n - 1]); }
    printf("\n%d %d %d %d\n", into(6), into(7), spin(3), dead(4));
    int v = 5, w = 9, two[2] = {1, 2};
    int r1 = alias(&v, &v), r2 = alias(&v, &w), r3 = alias_in(two, 9);
    printf("%d %d %d\n", r1, r2, r3);
    printf("%d %x %d %d %d\n", forward(3, 4), partial(0x12345678), never(6), one_side(6, 7, 1), one_side(60, 7, 0));
    int d[6] = {3, 1, 4, 1, 5, 9};
    printf("%d %d %g %d\n", later(d, 6), post(10), mixed(1.5, 9), nested(20));
    return 0;
}
