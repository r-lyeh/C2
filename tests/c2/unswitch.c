// a test that a loop can't change is asked before it, and the loop made twice: flags, modes, floats and NaN, a way
// out of the loop, a call, two tests in one loop, a flag the loop does change (not that one)
#include <stdio.h>
#include <math.h>
static int A[70], C[70]; static double D[70], E[70];
int sign(const int *a, int n, int neg) { int s = 0; for (int i = 0; i < n; i++) { if (neg) s -= a[i]; else s += a[i] * 2; } return s; }
void mode(double *d, const double *e, int n, int m, double k) { for (int i = 0; i < n; i++) { double v = e[i]; if (m == 1) v = v * k; else if (m == 2) v = v + k; d[i] = v; } }
void clear(int *a, const int *c, int n, int zero) { for (int i = 0; i < n; i++) { if (zero) a[i] = 0; else a[i] = c[i]; } }
int skip(const int *a, int n, int neg) { int s = 0; for (int i = 0; i < n; i++) { if (neg && a[i] < 0) continue; s += a[i]; } return s; }
int find(const int *a, int n, int v, int last) { int at = -1; for (int i = 0; i < n; i++) { if (a[i] == v) { at = i; if (!last) break; } } return at; }
int limit(const double *d, int n, double t, double u) { int c = 0; for (int i = 0; i < n; i++) { if (t < u) c++; if (!(t < u)) c += 100; if (d[i] > t) c += 10000; } return c; }
int changes(int n, int on) { int s = 0; for (int i = 0; i < n; i++) { if (on) s += i; else s -= 1; if (i == 7) on = !on; } return s; }
int trace(int n, int verbose) { int s = 1; for (int i = 0; i < n; i++) { s = s * 3 + i; if (verbose) printf("%d ", s); } return s; }
int nest(int h, int w, int odd, int sq) { int s = 0; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { if (odd && !(x & 1)) continue; if (sq) s += x * y; else s += x - y; } return s; }
int whiles(const int *p, int n, unsigned f) { int s = 0; while (n-- > 0) { if (f & 4) s ^= *p; if (f > 7) s += n; p++; } return s; }
static double sum(const double *d, int n) { double s = 0; for (int i = 0; i < n; i++) s += d[i]; return s; }
int main(void) {
    for (int i = 0; i < 70; i++) A[i] = i * 37 % 50 - 20, E[i] = i * 0.5;
    for (int f = 0; f < 3; f++) {
        mode(D, E, 70, f, 3); clear(C, A, 70 - f, f & 1);
        printf("%d %g %d %d %d %d\n", sign(A, 70, f), sum(D, 70), sign(C, 70, 0), skip(A, 70, f), changes(20, f), nest(9, 13, f & 1, f & 2));
    }
    printf("%d %d %d %d\n", find(A, 70, 5, 0), find(A, 70, 5, 1), find(A, 70, 99, 0), find(A, 0, 5, 1));
    printf("%d %d %d\n", limit(E, 70, 3, 4), limit(E, 70, 4, 3), limit(E, 70, NAN, 1));
    printf("| %d\n", trace(8, 1)); printf("%d\n", trace(8, 0));
    for (unsigned f = 0; f < 16; f += 3) printf("%d ", whiles(A, 70, f));
    printf("\n");
    return 0;
}
