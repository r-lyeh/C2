// flags: -j3
// the machine code of a program made by 3 threads: calls both ways, tables of functions, switches, labels' addresses,
// doubles in a pool of constants, structs by value, varargs, big functions, recursion
#include <stdarg.h>
#include <stdio.h>
typedef struct { double a, b; int c; } S;
static int even(int n);
static int odd(int n) { return n == 0 ? 0 : even(n - 1); }
static int even(int n) { return n == 0 ? 1 : odd(n - 1); }
static S mk(double a, int c) { S s = {a * 1.25, a / 3.0, c}; return s; }
static double sum(S s) { return s.a + s.b + s.c; }
static int vsum(int n, ...) { va_list l; va_start(l, n); int t = 0; while (n--) t += va_arg(l, int); va_end(l); return t; }
static int sw(int x) {
    switch (x) { case 0: return 7; case 1: return 3; case 2: return 9; case 3: return 1; case 4: return 8; case 5: return 2; case 6: return 6; default: return -1; }
}
static int threaded(const char *p) {
    static void *op[] = {&&inc, &&dbl, &&neg, &&end};
    int v = 1;
    goto *op[*p - '0'];
inc: v++; goto *op[*++p - '0'];
dbl: v *= 2; goto *op[*++p - '0'];
neg: v = -v; goto *op[*++p - '0'];
end: return v;
}
#define F(n) static int f##n(int x) { int t = x + n; for (int i = 0; i < 3; i++) t = t * 31 + (t >> 3) + i * n; return t ^ f0(x); }
static int f0(int x) { return x * 7 + 1; }
#define F10(n) F(n##0) F(n##1) F(n##2) F(n##3) F(n##4) F(n##5) F(n##6) F(n##7) F(n##8) F(n##9)
F10(1) F10(2) F10(3) F10(4) F10(5) F10(6) F10(7) F10(8) F10(9)
#define P10(n) f##n##0, f##n##1, f##n##2, f##n##3, f##n##4, f##n##5, f##n##6, f##n##7, f##n##8, f##n##9
static int (*const tab[])(int) = {P10(1), P10(2), P10(3), P10(4), P10(5), P10(6), P10(7), P10(8), P10(9)};
int main(void) {
    unsigned h = 0;
    for (int r = 0; r < 100; r++) for (int i = 0; i < 90; i++) h = h * 33 + (unsigned)tab[i](r);
    printf("%u\n%d %d\n%.6f\n%d\n", h, even(1000), odd(7), sum(mk(2.5, 4)), vsum(5, 1, 2, 3, 4, 5));
    for (int i = 0; i < 8; i++) printf("%d ", sw(i));
    printf("\n%d\n", threaded("0110123"));
    return 0;
}
