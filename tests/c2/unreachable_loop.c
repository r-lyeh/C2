/* a loop that is never entered, and its variables: MIR freed what still used them, and crashed (found by tests/fuzz.py) */
#include <stdio.h>
static double f(unsigned char p0, double p1) {
    int n = 0;
    for (size_t i = 0; i < (size_t)n; i++) {
        if (!1) p0 ^= 1;
        p1 += p0;
    }
    return p1 + p0;
}
static int g(int a) {
    int k = 0;
    if (0) { for (int i = 0; i < 9; i++) { if (a & 1) k ^= i; else a++; } }
    while (0 > 1) { if (k) a--; k++; }
    return a + k;
}
static volatile int zero = 0;
struct one { int m; };
static struct one h(void) {                            /* the same in a case that can't be */
    struct one r = {7};
    switch (256u) {
    case 5: {
        int n = zero + 20;
        for (int i = 2; i < n; i += 3) r.m = (int)r.m;
    } }
    return r;
}
int main(void) {
    printf("%d\n", h().m);
    for (int r = 0; r < 4; r++) printf("%g %d\n", f((unsigned char)r, r + .5), g(r));
    return 0;
}
