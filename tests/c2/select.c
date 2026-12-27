/* `x < lo ? lo : x` and small ifs with a conditional move (ir_select), and those that must stay branches */
// shape (x86-64): clamp has at least 2 sellts
// shape (x86-64): larger has at least 1 sellts
// shape (x86-64): pick has at least 1 seleqs
// shape (x86-64): both has at least 2 sellt
// shape (x86-64): runmax has at most 0 sellts      (each round would wait for the last one's m)
// shape (x86-64): search has at most 0 sellts      (lo makes the next address)
// shape (x86-64): count_of has at most 0 seleqs      (x == k: rarely true, a branch is guessed)
#include <stdio.h>
int clamp(int *a, int n, int lo, int hi) { int s = 0; for (int i = 0; i < n; i++) { int x = a[i]; if (x < lo) x = lo; if (x > hi) x = hi; s += x; } return s; }
int larger(int *a, int *b, int n) { int s = 0; for (int i = 0; i < n; i++) s = s * 3 + (a[i] > b[i] ? a[i] : b[i]); return s; }
int pick(int *a, int n, int p, int q) { int s = 0; for (int i = 0; i < n; i++) s = s * 3 + (a[i] & 1 ? p : q); return s; }
long both(long *a, int n) { long s = 0, t = 0; for (int i = 0; i < n; i++) { long x = a[i], y = 7; if (x < 3) { y = x + 1; x = 3; } else y = x - 1; s = s * 3 + x; t += y * s; } return s ^ t; }
int runmax(int *a, int n) { int m = a[0]; for (int i = 1; i < n; i++) if (a[i] > m) m = a[i]; return m; }
int search(int *a, int n, int x) { int lo = 0; while (n > 1) { int h = n / 2; if (a[lo + h] <= x) lo += h; n -= h; } return lo; }
int count_of(int *a, int n, int k) { int s = 0; for (int i = 0; i < n; i++) if (a[i] == k) s = i; return s; }
#define EACH(T, name) static void name(void) { static const long v[] = {0, 1, -1, 5, 2147483647, -2147483647L - 1, 4294967295, 4294967296, -4294967297, 255, 128}; unsigned long h = 0; \
    for (int i = 0; i < 11; i++) for (int j = 0; j < 11; j++) { T p = (T)v[i], q = (T)v[j]; \
        long r1 = p < q ? 11 : i, r2 = p <= q ? j : 12, r3 = p > q ? i + 1 : j, r4 = p >= q ? 14 : 15, r5 = p == q ? i : 16, r6 = p != q ? 17 : j, r7 = p < 5 ? i : j, r8 = p ? 3 : j; \
        T m = p; if (q < m) m = q; T w = q; if (w > 5) { w = 5; r8 = i; } \
        h = h * 31 + (unsigned long)(r1 + r2 * 3 + r3 * 5 + r4 * 7 + r5 * 11 + r6 * 13 + r7 * 17 + r8 * 19) + (unsigned long)m + (unsigned long)w; } \
    printf("%-14s %lx\n", #T, h); }
typedef unsigned U; typedef unsigned long UL; typedef unsigned char UC;
EACH(int, f1) EACH(U, f2) EACH(long, f3) EACH(UL, f4) EACH(short, f5) EACH(UC, f6) EACH(double, f7)
int main(void) {
    int a[] = {5, -9, 40, 7, 7, 12, -3, 99, 0, 8}, b[] = {6, -10, 3, 80, 7, -12, 3, 9, 1, 2}, s[] = {1, 3, 5, 7, 9, 11, 13, 15, 17, 19}; long l[] = {5, 1, -4, 3, 2, 9};
    printf("%d %d %d %ld %d %d %d\n", clamp(a, 10, 0, 20), larger(a, b, 10), pick(a, 10, 4, 9), both(l, 6), runmax(a, 10), search(s, 10, 12), count_of(a, 10, 7));
    f1(); f2(); f3(); f4(); f5(); f6(); f7();
    return 0;
}
