/* Sums in memory (`*sum += a[i]`, p->n++: ir_keep) and limits in memory (`i < v->n`: ir_apart), with memory that overlaps:
   a sum that's an item of its own array, a limit that the loop overwrites, one that is the array's own pointer's neighbour */
// shape: sum's inner loop under 6 instructions      (*s isn't read: 6 with it)
// shape: fill has at least 1 ublt      (the test; 0 without)
#include <stdio.h>
typedef struct { int *data; int n; } Vec;
typedef struct { double total; int count; short top; unsigned char last; } Acc;
void sum(long *s, long *a, long n) { for (long i = 0; i < n; i++) *s += a[i]; }
void sum4(int *s, int *a, int n) { for (int i = 0; i < n; i++) *s += a[i]; }
void acc(Acc *p, double *a, int n) { for (int i = 0; i < n; i++) { p->total += a[i]; p->count++; p->top += 9000; p->last += 77; } }
void fill(Vec *v, int k) { for (int i = 0; i < v->n; i++) v->data[i] = k; }
void add(Vec *v, Vec *w) { for (int i = 0; i < v->n; i++) v->data[i] += w->data[i]; }
void upto(int *a, const int *n) { for (long i = 0; i <= *n; i++) a[i] = (int)i + 1; }
void shorts(short *a, short *n, short *s) { for (int i = 0; i < *n; i++) { a[i] = (short)(i * 3); *s += a[i]; } }
void odd(int *s, int *a, int n) { for (int i = 0; i < n; i++) if (a[i] & 1) *s += a[i]; }
int until(int *s, int *a, int n) { int i; for (i = 0; i < n; i++) { *s ^= a[i]; if (*s == 7) break; } return i; }
void two(int *s, int *t, int *a, int n) { for (int i = 0; i < n; i++) { *s += a[i]; *t += *s; } }
void konst(unsigned char *s, int *a, int n) { for (int i = 0; i < n; i++) { a[i] += *s; *s = 300; } }
void mat(int n, long **c, long **a, long **b) { for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) for (int k = 0; k < n; k++) c[i][j] += a[i][k] * b[k][j]; }
int main(void) {
    long l[12]; int x[24];
    #define SET for (int i = 0; i < 12; i++) l[i] = i + 1; for (int i = 0; i < 24; i++) x[i] = i % 5 + 1;
    #define SHOW(z, n) for (int i = 0; i < n; i++) printf("%ld ", (long)z[i]); printf("\n");
    for (int at = 0; at < 12; at += 3) { SET sum(&l[at], l, 12); SHOW(l, 12) }
    for (int at = 0; at < 24; at += 7) { SET sum4(&x[at], x, 24); SHOW(x, 24) }
    Acc p = {1}; double d[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}; acc(&p, d, 10); printf("%g %d %d %d\n", p.total, p.count, p.top, p.last);
    for (int n = 0; n < 24; n += 5) for (int at = 0; at < 24; at += 5) {   /* the limit, among what is filled: it ends sooner, or later */
        SET union { Vec v; int i[6]; } u; u.v.data = at < 20 ? x : u.i + 2; u.v.n = n;
        if (at == 20) u.v.n = n ? 3 : 0;
        fill(&u.v, 2); SHOW(x, 24) printf("%d\n", u.v.n);
    }
    SET Vec v = {x, 20}, w = {x + 3, 20}; add(&v, &w); SHOW(x, 24) SET add(&w, &v); SHOW(x, 24)
    SET for (int n = 0; n < 14; n += 3) { x[6] = n; upto(x, &x[6]); SHOW(x, 24) SET }
    short s[80]; for (int at = 0; at < 20; at += 6) { for (int i = 0; i < 80; i++) s[i] = 5; s[at] = 14; shorts(s, &s[at], &s[(at + 9) % 20]); SHOW(s, 20) }
    SET odd(&x[4], x, 24); SHOW(x, 24) SET printf("%d ", until(&x[9], x, 24)); SHOW(x, 24)
    SET two(&x[2], &x[3], x, 24); SHOW(x, 24) SET two(&x[5], &x[5], x, 12); SHOW(x, 24) SET konst((unsigned char *)&x[11], x, 24); SHOW(x, 24)
    long m[9] = {1, 0, -1, 1, 1, 0, 0, -1, 1}, r[9] = {0}, *a[] = {m, m + 3, m + 6}, *c[] = {r, r + 3, r + 6};
    mat(3, c, a, a); SHOW(r, 9) mat(3, a, a, a); SHOW(m, 9)
    return 0;
}
