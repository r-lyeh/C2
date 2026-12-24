/* `while (n--) *p++ = 0;` and its likes as memset and memmove, min and max as one instruction, a value computed
   only where a branch needs it, local arrays in one block, unsigned indexes */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stddef.h>
#define NI __attribute__((noinline)) static

NI int *fill_down(int *p, int n) { while (n--) *p++ = 0; return p; }
NI int fill_left(int *p, int n) { while (n-- > 0) *p++ = -1; return n; }
NI char *copy_down(char *p, const char *q, size_t n) { while (n--) *p++ = *q++; return p; }
NI double *fill_to(double *p, double *e) { while (p < e) *p++ = 0; return p; }
NI int *copy_to(int *p, int *e, const int *q) { for (; p != e; p++, q++) *p = *q; return p; }
NI int fill_up(short *p, int n) { int i; for (i = 0; i < n; i++) *p++ = 0x0101; return i; }
NI int copy_do(char *p, char *q, int n) { do *p++ = *q++; while (--n); return n; }
NI void fill_char(char *p, char *e, char c) { while (p < e) *p++ = c; }
NI void minus_zero(double *p, double *e) { while (p < e) *p++ = -0.0; }
NI void not_bytes(int *p, int n) { while (n--) *p++ = 258; }
NI size_t odd_end(char *a, size_t bytes) { short *p = (short *)a, *e = (short *)(a + bytes); size_t n = 0; for (; p < e; p++) *p = 0; return (size_t)((char *)p - a) + n; }

#define MM(T, n) \
NI T n##_a(T a, T b) { return a < b ? a : b; }  NI T n##_b(T a, T b) { return a > b ? a : b; } \
NI T n##_c(T a, T b) { return a < b ? b : a; }  NI T n##_d(T a, T b) { return a > b ? b : a; } \
NI T n##_e(T a, T b) { return a <= b ? a : b; } NI T n##_f(T a, T b) { return !(a < b) ? a : b; } \
NI T n##_g(T *p, int n) { T m = p[0]; for (int i = 1; i < n; i++) if (p[i] > m) m = p[i]; return m; } \
NI T n##_h(T x) { if (x > 1) x = 1; if (x < 0) x = 0; return x; }
MM(double, d) MM(float, f)
static void show(double x) { if (isnan(x)) printf("nan "); else printf("%s%g ", signbit(x) ? "-" : "", fabs(x)); }

typedef struct { int kind, a, b, next; } Item;
static int reads;
NI int in_branch(Item *p, int n, int k, int m) {       /* a / m and a load, for one kind in ten */
    int s = 0;
    for (int i = 0; i < n; i++) {
        int q = p[i].a / m, r = p[i].b % (m + 1), t = q * 3 - r;
        if (p[i].kind == k) { if (q & 1) s += r + t; else s += q; s ^= t; }
        else if (p[i].kind == k + 1) p[i].b = 7, s += r;   /* (the old b, read before it's changed) */
    }
    return s;
}
NI int after_store(int *p, int *q, int c) { int v = *p; *q = 9; if (c) return v; return c; }        /* p == q: the old one */
NI int out_of_loop(int *p, int n) { int last = 0, i; for (i = 0; i < n; i++) { last = p[i] * 7 % 5; if (p[i] < 0) break; } return last * 100 + i; }

NI int frame(const unsigned char *s, int n) {
    int count[256], first[256]; short where[16]; char tmp[80]; struct { int a; double b; } one = {3, 0.5};
    memset(count, 0, sizeof count); memset(where, 0, sizeof where);
    for (int i = 0; i < 256; i++) first[i] = -1;
    for (int i = 0; i < 80; i++) tmp[i] = (char)(i * 3);
    int *p = count + 4, *e = &count[250];
    for (int i = 0; i < n; i++) { count[s[i]]++; if (first[s[i]] < 0) first[s[i]] = i; where[s[i] & 15] += (short)tmp[i % 80]; one.a += where[3]; }
    int t = one.a + (int)(one.b * 4);
    for (; p < e; p++) t = (int)((unsigned)t * 5 + (unsigned)*p + (unsigned)first[p - count]);
    return t + (int)(e - p);
}
NI unsigned zext(const unsigned char *b, unsigned i, unsigned j, const unsigned *w) {   /* i wraps: 32 bits */
    unsigned s = 0;
    for (int k = 0; k < 5; k++) { s = s * 7 + b[i] + b[j - 3]; i++, j++; }
    unsigned long long wide = i - 100u; int neg = -5; unsigned u = (unsigned)neg + 6u;
    return s + (unsigned)(wide >> 32) + (unsigned)(wide % 1000) + w[u] + w[(unsigned)(neg + 7)];
}

int main(void) {
    static int w[300]; static char c[400], big[400]; static double d[100]; static short h[300];
    int sizes[] = {1, 2, 15, 16, 17, 64, 100, 255};
    for (int k = 0; k < 8; k++) {
        int n = sizes[k]; unsigned long long s = 0;
        for (int i = 0; i < 300; i++) w[i] = i + 1, h[i] = (short)i;
        for (int i = 0; i < 400; i++) c[i] = (char)(i * 7), big[i] = (char)i;
        for (int i = 0; i < 100; i++) d[i] = i + 1;
        s = s * 31 + (unsigned long long)(fill_down(w + 1, n) - w); s = s * 31 + (unsigned long long)w[n] + w[n + 1];
        s = s * 31 + (unsigned long long)(copy_down(c + 3, big, (size_t)n) - c);
        s = s * 31 + (unsigned long long)(copy_down(c + 10, c + 9, (size_t)n) - c);            /* (repeats c[9]) */
        s = s * 31 + (unsigned long long)(copy_down(c + 20, c + 22, (size_t)n) - c);
        s = s * 31 + (unsigned long long)(copy_to(w + 5, w + 5 + n, w + 4) - w);
        s = s * 31 + (unsigned long long)fill_left(w + 20, n) + (unsigned long long)fill_up(h + 2, n) + (unsigned long long)copy_do(big + 100, big, n);
        fill_char(c + 100, c + 100 + n, (char)n);
        if (n < 90) s = s * 31 + (unsigned long long)(fill_to(d + 1, d + 1 + n) - d), minus_zero(d + 50, d + 50 + n % 50);
        not_bytes(w + 200, n % 90);
        for (int i = 0; i < 300; i++) s = s * 31 + (unsigned long long)w[i] + (unsigned long long)h[i];
        for (int i = 0; i < 400; i++) s = s * 31 + (unsigned long long)c[i] + (unsigned long long)big[i];
        for (int i = 0; i < 100; i++) s = s * 31 + (unsigned long long)(signbit(d[i]) ? -1 : (int)d[i]);
        printf("%d %llx\n", n, s);
    }
    memset(big, 1, sizeof big);
    size_t oe = odd_end(big, 129), o2 = odd_end(big + 200, 64);
    printf("%d %d %d %d\n", (int)oe, big[129], big[130], (int)o2);
    printf("%d %d %d\n", fill_left(w, 0), fill_left(w, -3), fill_up(h, -1));

    double v[6] = {0.0, -0.0, 1, 2.5, -3, NAN}; float g[6];
    for (int i = 0; i < 6; i++) g[i] = (float)v[i];
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 6; j++) {
            show(d_a(v[i], v[j])); show(d_b(v[i], v[j])); show(d_c(v[i], v[j])); show(d_d(v[i], v[j])); show(d_e(v[i], v[j])); show(d_f(v[i], v[j]));
            show(f_a(g[i], g[j])); show(f_b(g[i], g[j])); show(f_c(g[i], g[j])); show(f_d(g[i], g[j])); show(f_e(g[i], g[j])); show(f_f(g[i], g[j])); puts("");
        }
        show(d_g(v, i + 1)); show(d_g(v + i, 6 - i)); show(d_h(v[i])); show(f_g(g, i + 1)); show(f_g(g + i, 6 - i)); show(f_h(g[i])); puts("");
    }

    static Item it[100];
    for (int i = 0; i < 100; i++) it[i].kind = i % 10, it[i].a = i * 37, it[i].b = i * 11;
    int r1 = in_branch(it, 100, 3, 7), r2 = in_branch(it, 100, 3, 2), x = 5, y = 6;
    int a1 = after_store(&x, &x, 1), a2 = after_store(&y, &x, 1);
    int l[6] = {3, 4, 5, -1, 6, 7};
    printf("%d %d %d %d %d %d %d\n", r1, r2, a1, a2, out_of_loop(l, 6), out_of_loop(l, 3), out_of_loop(l, 0));
    unsigned char s[200]; unsigned t[4] = {1, 20, 300, 4000};
    for (int i = 0; i < 200; i++) s[i] = (unsigned char)(i * 13);
    printf("%d %d %u\n", frame(s, 200), frame(s, 0), zext(s + 100, 4294967295u - 4294967195u - 90, 13, t));
    return 0;
}
