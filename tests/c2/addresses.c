/* constants folded into addresses ([y + 8], y = x + 16: [x + 24]), and what must not be: a loop's own step,
   an index of another size, a struct passed whole; loops unrolled, then simplified again; a big switch in a loop */
#include <stdio.h>
#include <string.h>
typedef struct { int k; double d; } V;
typedef struct { int n; V v[6]; struct { char c; V w[3]; } in[2]; } S;
typedef struct { int a[8]; } Big;
static int whole(Big b, int i) { return b.a[i] + b.a[7]; }
static int at(S *s, int i) { S *t = s; V *p = &t->in[1].w[0]; p += 2; p -= 1; return p->k + (int)p[1].d + s->v[i + 2].k + s->v[i + 2 - 1].k; }
static int steps(int *p, int n) { int t = 0; int *e = p + n; while (p < e) { p += 2; t += p[-2] * 3 + p[-1]; } return t; }
static int links(int *next, int i, int stop) { int n = 0; do { if (i == stop) return n; n++; i = next[i]; } while (i >= 0); return -n; }
static void copy_down(V *res, V *from, V *top, int want) { int i; for (i = want; i != 0 && from < top; i--) *res++ = *from++; while (i-- > 0) (res++)->k = -1; }
static unsigned fixed(const unsigned *a) { unsigned h = 7; for (int i = 1; i < 4; i++) h = h * 31 + a[i] + a[i - 1]; for (int i = 6; i > 0; i -= 2) h ^= a[i] << i; return h; }
static int wrap(char *base, unsigned i) { unsigned j = i + 0xfffffffeu; return base[j + 3] * 10 + base[(unsigned char)(i + 255)]; }   /* 32 bits: they wrap */
static long run(const unsigned char *pc, int *r) {
    long steps_ = 0;
    int *base = r;
    for (;; steps_++) {
        int op = *pc++;
        switch (op & 15) {
        case 0: return steps_ * 1000 + r[0];
        case 1: base[pc[0]] = pc[1]; pc += 2; break;
        case 2: base[pc[0]] += base[pc[1]]; pc += 2; break;
        case 3: for (int i = 0; i < pc[0]; i++) base[i + 4] = 0; pc++; break;
        case 4: if (--base[pc[0]] > 0) { pc -= pc[1]; continue; } pc += 2; break;
        case 5: { int t = 0; for (int i = 0; i < 8; i++) { for (int j = 0; j < pc[0]; j++) t += base[i] ^ j; } base[3] = t & 1023; pc++; break; }
        case 6: base[2] = steps_ & 1 ? base[1] : base[0]; break;
        default: base[1]++; break;
        }
        if (base[0] > 1000000) base[0] -= 1000000;
    }
}
int main(void) {
    S s; memset(&s, 0, sizeof s);
    for (int i = 0; i < 6; i++) s.v[i].k = i * i + 1, s.v[i].d = i;
    s.in[1].w[1].k = 100, s.in[1].w[2].d = 1000;
    printf("%d %d\n", at(&s, 0), at(&s, 3));
    Big b; for (int i = 0; i < 8; i++) b.a[i] = i * 3;
    printf("%d\n", whole(b, 2));
    int a[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, nx[6] = {3, -1, 1, 5, 0, 2};
    printf("%d %d\n", steps(a, 10), steps(a, 4));
    printf("%d %d %d\n", links(nx, 0, 2), links(nx, 0, 4), links(nx, 4, 1));
    V from[7], to[7]; for (int i = 0; i < 7; i++) from[i].k = i + 1, from[i].d = i / 2.0, to[i].k = 9, to[i].d = 0;
    copy_down(to, from + 1, from + 6, 6); for (int i = 0; i < 7; i++) printf("%d:%g ", to[i].k, to[i].d); puts("");
    copy_down(to + 1, to, to + 5, 5); for (int i = 0; i < 7; i++) printf("%d:%g ", to[i].k, to[i].d); puts("");
    unsigned u[8] = {1, 20, 300, 4000, 50000, 6, 7, 8};
    printf("%u\n", fixed(u));
    char c[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    printf("%d %d\n", wrap(c, 1), wrap(c, 4));
    unsigned char code[] = {1, 0, 3, 1, 1, 5, 3, 3, 2, 0, 1, 5, 2, 7, 6, 2, 2, 3, 4, 1, 14, 6, 0};
    int r[16] = {0};
    printf("%ld", run(code, r)); for (int i = 0; i < 8; i++) printf(" %d", r[i]); puts("");
    return 0;
}
