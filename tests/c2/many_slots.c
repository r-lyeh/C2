// functions with hundreds of structs and arrays on their stack: one block at every level, each at its own place in it;
// passed by value and by address, returned, indexed, copied, in loops and branches
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
typedef struct { float x, y, z; } V;
typedef struct { long long a[4]; char n[9]; } B;
static V mk(float x, float y, float z) { V v = {x, y, z}; return v; }
static V add(V a, V b) { V v = {a.x + b.x, a.y + b.y, a.z + b.z}; return v; }
static B big(int i) { B b; for (int k = 0; k < 4; k++) b.a[k] = i * (k + 1); sprintf(b.n, "n%d", i); return b; }
static double use(const V *v) { return v->x + 2 * v->y + 3 * v->z; }
static int swap2(B *a, B *b) { B t = *a; *a = *b; *b = t; return a->n[1]; }
static double sum(int n, ...) { va_list l; va_start(l, n); double t = 0; while (n--) { V v = va_arg(l, V); t += use(&v); } va_end(l); return t; }
#define ONE(N_) { V p = add(mk(N_, t, 1), (V){2, N_, 0}), q = p, ar[3] = {p, q, {N_, N_, N_}}; int ix = (N_ + s) % 3; B b = big(N_), c = big(N_ + 1); \
    for (int k = 0; k < 3; k++) { V w = add(ar[k], ar[ix]); d += use(&w); ar[k] = w; } \
    if (N_ & 1) s += swap2(&b, &c); else s += (int)c.a[ix]; \
    d += use(&ar[ix]) + sum(2, p, ar[1]); s += (int)b.a[3] + (int)strlen(b.n) + (int)sizeof ar; }
#define TEN(n) ONE(n##0) ONE(n##1) ONE(n##2) ONE(n##3) ONE(n##4) ONE(n##5) ONE(n##6) ONE(n##7) ONE(n##8) ONE(n##9)
static double all(int s, float t, int *out) {
    double d = 0;
    TEN(1) TEN(2) TEN(3) TEN(4) TEN(5) TEN(6)
    *out = s;
    return d;
}
int main(void) { int s; double d = all(3, 0.5f, &s); printf("%.1f %d\n", d, s); d = all(4, 0.25f, &s); printf("%.1f %d\n", d, s); }
