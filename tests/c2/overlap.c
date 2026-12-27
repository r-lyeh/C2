/* What a loop reads each round, though it stores: once, when a test before it says that they are apart (ir_apart); and the last
   round's value, kept (ir_carry).  Here with memory that does overlap: rows that are their own table, a store into the next read */
// shape: mul has at least 2 ublt      (the tests; 0 without the pass)
// shape: sums's inner loop under 6 instructions      (a[i - 1] isn't read: 6 with it)
#include <stdio.h>
#include <string.h>
void mul(int n, int **a, int **b, int **c) { for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { unsigned s = 0; for (int k = 0; k < n; k++) s += (unsigned)a[i][k] * b[k][j]; c[i][j] = (int)s; } }
void copy(long **t, long **from, int i, int k, int n) { for (int j = 0; j < n; j++) t[i][j] = from[k][j]; }
void sums(int *a, int n) { for (int i = 1; i < n; i++) a[i] += a[i - 1]; }
void sums2(int *a, int *b, int n) { for (int i = 1; i < n; i++) { a[i] = a[i - 1] + b[i]; } }
void down(long *a, int n) { for (int i = n - 2; i >= 0; i--) a[i] = a[i + 1] * 3 + i; }
void bytes(unsigned char *a, int n) { for (int i = 1; i < n; i++) a[i] = a[i] ^ (a[i - 1] + 200); }
void lcs(int *d, int *p, const char *s, char c, int n) { for (int j = 1; j < n; j++) { int k = d[j - 1] > p[j] ? d[j - 1] : p[j]; d[j] = s[j] == c ? p[j - 1] + 1 : k; } }
void some(int *a, int n) { for (int i = 1; i < n; i++) { if (a[i] & 1) continue; a[i] = a[i - 1] + 1; } }
void ends(int *a, int n) { for (int i = 1; i < n; i++) { if (a[i] == 5) break; a[i] = a[i - 1] + 2; } }
void two(short *a, int n) { for (int i = 2; i < n; i += 2) { a[i] = a[i - 2] - 9; } }
void part(int *a, short *b, int n) { for (int i = 1; i < n; i++) a[i] = a[i - 1] + b[i]; }
int main(void) {
    int m[3][4] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}, r[3][4] = {{0}}, *a[] = {m[0], m[1], m[2]}, *c[] = {r[0], r[1], r[2]}, *d[] = {m[0], m[0] + 1, m[1]};
    mul(3, a, a, c); mul(3, a, a, a); mul(3, d, a, d);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) printf("%d %d ", r[i][j], m[i][j]);
    printf("\n");
    static long u[64]; long **t = (long **)u;
    for (int n = 0; n <= 20; n += 5) for (int at = 0; at < 12; at++) {   /* a table of rows, itself one of the rows */
        for (int i = 0; i < 64; i++) u[i] = (long)&u[(i * 7 + at) % 32];
        u[2] = (long)&u[at];
        copy(t, t + at % 3, 2, 3, n);
        unsigned long h = 0;
        for (int i = 0; i < 64; i++) h = h * 31 + (unsigned long)((long *)u[i] - u);
        printf("%lx ", h & 0xffff);
    }
    printf("\n");
    int x[12], y[12]; long l[12]; unsigned char b[12]; short s[12];
    #define FILL for (int i = 0; i < 12; i++) x[i] = i * 5 % 7, y[i] = i & 3, l[i] = i, b[i] = i * 77, s[i] = i * 3000;
    #define SHOW(z) for (int i = 0; i < 12; i++) printf("%ld ", (long)z[i]); printf("\n");
    FILL sums(x, 12); SHOW(x) FILL sums(x, 1); SHOW(x) FILL sums2(x, x + 1, 11); SHOW(x) FILL sums2(x + 1, x, 11); SHOW(x) FILL down(l, 12); SHOW(l) FILL bytes(b, 12); SHOW(b)
    FILL lcs(x, y, "abcabcabcabc", 'c', 12); SHOW(x) FILL lcs(x + 1, x, "abcabcabcabc", 'c', 11); SHOW(x) FILL some(x, 12); SHOW(x) FILL ends(x, 12); SHOW(x) FILL two(s, 12); SHOW(s) FILL part(x, (short *)x, 12); SHOW(x)
    return 0;
}
