// many variables in one function (they're looked up by hash): shadowed, gone, declared again, as parameters, in macros;
// and many loops with a counter of the same name, some with constants kept in registers
#include <stdio.h>
#define V(n) int a##n = n, b##n = a##n * 2, c##n = b##n + a##n;
#define T(n) t += a##n + b##n * 3 + c##n * 5;
#define ALL(X) X(0) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12) X(13) X(14) X(15)
#define L(n) for (int i = 0; i < n + 3; i++) { x[i] = x[i] * 0.5 + 1.25 * n; s += i ^ n; } for (int i = n; i >= 0; i--) { double i2 = x[i & 15]; s += (int)(i2 * 2.0); }
static int f(int a1, int z) {
    int t = 0;
    {
        ALL(V)
        ALL(T)
        { int a3 = 1000, a15 = 7; t += a3 + a15 + b3; { int a3 = 5; t += a3; } t += a3; }
        t += a3;
    }
    t += a1 * 100000 + z;
    { ALL(V) int d3 = a3; { ALL(V) a3 = 50; t += a3 + d3; } t += a3 + c15; }
    return t;
}
static int g(void) {
    double x[32] = {1, 2, 3};
    int s = 0;
    ALL(L) ALL(L) ALL(L)
    for (int i = 0; i < 32; i++) s += (int)x[i];
    return s;
}
int main(void) { printf("%d %d\n", f(3, 4), g()); }
