// #pragma omp parallel for in C: each clause, the shapes of a header, a pointer, a variable-length array, and
// loops that stay plain ones (a break out of it); the results of gcc -fopenmp
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <threads.h>
int g[1000];
struct P { double x, y; };
static int work(int n) { int c = 0; for (int i = 2; i < n; i++) { int p = 1; for (int j = 2; j * j <= i; j++) if (i % j == 0) { p = 0; break; } c += p; } return c; }
#define PAR _Pragma("omp parallel for reduction(+:s)")
int main(void) {
    int n = 1000, i, t, hits = 0; long s = 0; double d = 0, mx = -1e9, mn = 1e9; double a[1000]; struct P p = {1, 2};
#pragma omp parallel for num_threads(4)
    for (int i = 0; i < n; i++) g[i] = i * i % 1000;
#pragma omp parallel for reduction(+:s) schedule(static)
    for (i = 0; i < n; i++) s += g[i];
    printf("%ld i=%d\n", s, i);
#pragma omp parallel for private(t) reduction(max:mx) reduction(min : mn)
    for (i = 0; i < n; i += 3) { t = g[i] - 500; a[i] = sqrt(i) + t; if (a[i] > mx) mx = a[i]; if (a[i] < mn) mn = a[i]; }
    printf("%.4f %.4f i=%d\n", mx, mn, i);
#pragma omp parallel for
    for (i = n - 1; i >= 0; i -= 7) { if (g[i] > 500) continue;
#pragma omp critical
        hits++;
    }
    printf("%d i=%d\n", hits, i);
#pragma omp parallel for num_threads(4) if (n > 10) reduction(+:d)
    for (unsigned k = 0; k < 100; ++k) { p.x += 0; d += work(100 + k) * p.y; }
    printf("%.1f\n", d);
    int m = 40; static double mat[40][40]; double v[m]; int step = 2;
#pragma omp parallel for collapse(2)
    for (int r = 0; r < m; r++) for (int c = 0; c < m; c++) mat[r][c] = r * c;
#pragma omp parallel for
    for (int r = 0; r < m; r += step) { v[r] = 0; for (int c = 0; c < m; c++) v[r] += mat[r][c]; if (sizeof v != m * 8) abort(); }
    for (int r = 1; r < m; r += 2) v[r] = 0; d = 0; for (int r = 0; r < m; r++) d += v[r]; printf("%.1f\n", d);
    int last = -1, any = 0, all = 1;
#pragma omp parallel for lastprivate(last) reduction(||:any) reduction(&&:all)
    for (int *q = g; q < g + n; q++) { last = *q; any = any || *q == 7; all = all && *q >= 0; }
    printf("%d %d %d\n", last, any, all);
    s = 0;
    PAR for (int i = 0; i <= 10; i++) s += i;
    printf("%ld\n", s);
#pragma omp parallel default(none) shared(n, g, s) private(t)
#pragma omp for reduction(+:s)
    for (int i = 0; i < n; i++) { t = i; s += t; }
    printf("%ld\n", s);
    int at = -1;
#pragma omp parallel for
    for (int i = 0; i < n; i++) if (g[i] == 225) { at = i; break; }
    printf("%d\n", at);
    int cnt = 0;
#pragma omp parallel for
    for (int i = 0; i < n; i++)
#pragma omp atomic
        cnt += i;
    printf("%d\n", cnt);
}
