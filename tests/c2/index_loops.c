// arrays in loops: elements of any size walked by a pointer (strength reduction), y * w + x and x - 1 as 64-bit
// indices, a global array's address held: up, down, by steps, with ways out and the counter read after
#include <stdio.h>
typedef struct { int a, b, c; } T12;
typedef struct { double x; int n; long long k[3]; } T40;
typedef struct { char r, g, b; } T3;
static T12 t[64]; static T40 f[64]; static T3 px[16 * 16]; static int G[16][16], A[300]; static short H[16][19];
int fields(T12 *p, int n) { int s = 0; for (int i = 0; i < n; i++) { p[i].b = p[i].a + i; s += p[i].b ^ p[i].c; } return s; }
int down(T12 *p, int n) { unsigned s = 0; int i; for (i = n - 1; i >= 0; i -= 3) s = s * 3 + p[i].a; return (int)(s + i); }
int two(T12 *p, T40 *q, int n) { int s = 0; for (int i = 1; i < n - 1; i++) { q[i].n = p[i - 1].a + p[i + 1].c; s += q[i].n + (int)q[i + 1].k[1]; } return s; }
int out(T40 *q, int n, int v) { int i; for (i = 0; i < n; i++) { if (q[i].n == v) break; if (q[i].n & 1) continue; q[i].k[0]++; } return i; }
int after(T12 *p, int n) { int i = 0, s = 0; while (i < n) { s += p[i].a; i++; s += p[i].b; } return s * 100 + i; }
long gray(T3 *p, int w, int h) { long s = 0; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { T3 *q = &p[y * w + x]; q->g += x; s += q->r * 3 + q->g * 6 + q->b; } return s; }
int stencil(int n) { int s = 0; for (int y = 1; y < n - 1; y++) for (int x = 1; x < n - 1; x++) s += G[y - 1][x] + G[y + 1][x] + G[y][x - 1] + G[y][x + 1] - 4 * G[y][x]; return s; }
int diag(int n) { int s = 0; for (int i = 0; i < n; i++) { s += G[i][i] - H[i][i + 2]; H[i][i] = s; } return s; }
int offset(int *a, int off, int n) { int s = 0; for (int i = 0; i < n; i++) s += a[i + off] * a[off - i] - a[n - i]; return s; }
int global(int n) { int s = 0; for (int i = 0; i < n; i++) s += A[i]; return s; }
long stride(T40 *q, long n, long by) { long s = 0; for (long i = 0; i < n; i += by) s += q[i].n * i; return s; }
/* sums that do wrap: not addresses, so they stay 32 bits (as with -fwrapv) */
long long wraps(int i0, int n) { long long s = 0; for (int i = 0; i < n; i++) { int k = (int)((unsigned)i + (unsigned)i0); s += (long long)k; } return s; }
#define P(e) printf("%lld ", (long long)(e))              /* (one at a time: they change the arrays) */
int main(void) {
    for (int i = 0; i < 64; i++) t[i].a = i * 7 % 50, t[i].c = i, f[i].n = i * 3, f[i].k[1] = -i;
    for (int i = 0; i < 256; i++) px[i].r = i, px[i].b = i * 3, G[i / 16][i % 16] = i * i % 91, A[i] = i ^ 5;
    for (int n = 0; n < 9; n += 2) { P(fields(t, n)); P(down(t, n)); P(after(t, n)); puts(""); }
    P(fields(t, 64)); P(down(t, 64)); P(after(t, 63)); puts("");
    P(two(t, f, 40)); P(out(f, 64, 150)); P(out(f, 64, 1)); P(f[4].k[0]); puts("");
    P(gray(px, 16, 16)); P(gray(px, 5, 9)); P(stencil(16)); P(stencil(2)); puts("");
    P(diag(16)); P(offset(A + 100, 20, 21)); P(offset(A + 100, -50, 30)); P(global(256)); puts("");
    P(stride(f, 64, 1)); P(stride(f, 64, 7)); P(wraps(2147483600, 100)); puts("");
    return 0;
}
