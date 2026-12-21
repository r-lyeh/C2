/* int (*f)(): a call passes its arguments promoted, as C says */
#include <stdio.h>
struct S { double x, y, z; };
int add(int a, int b) { return a + b; }
double half(double x) { return x / 2; }
double mix(int a, double b, long long c, char *s) { return a + b + c + s[0]; }
double sum(struct S s) { return s.x + s.y + s.z; }
int none(void) { return 7; }
int (*table[])() = {add, none};
int apply(int g(), int x) { return g(x, x); }
int main(void) {
    double (*h)() = half, (*m)() = mix, (*k)() = sum;
    float f = 3;
    short a = 2;
    unsigned char b = 3;
    struct S s = {1, 2, 3};
    printf("%d %d %g %g %g %d\n", table[0](a, b), table[1](), h(f), m(a, f, 5LL, "A"), k(s), apply(add, 21));
    return 0;
}
