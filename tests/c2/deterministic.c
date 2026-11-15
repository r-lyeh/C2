// flags: -det
/* c2 -det (C2_set_deterministic): the same results on x86 and ARM, JIT, interpreter and c2 -C */
#include <stdio.h>
#include <limits.h>

int main(void) {
#ifdef __C2_DETERMINISTIC__
    puts("deterministic");
#endif
    volatile int m = INT_MIN, n1 = -1, one = 1, k = 40;
    volatile long long M = LLONG_MIN, N1 = -1;
    printf("%d %d %lld %lld\n", m / n1, m % n1, M / N1, M % N1);   /* x86 would crash */
    int q = m; q /= n1; int r = 7; r %= n1;
    printf("%d %d\n", q, r);
    volatile double big = 1e30, nb = -1e30, zero = 0.0, u = 1e19; volatile float fb = 3e38f;
    double nan = zero / zero;
    printf("%lld %lld %lld %llu %lld %d %d\n", (long long)big, (long long)nb, (long long)nan,
           (unsigned long long)u, (long long)fb, (int)-2.5, (int)big);   /* x86: INT64_MIN for the first */
    printf("%d %d %u\n", 1 << 40, one << k, 0x80000000u >> 33);         /* folded as run: mod 32 */
    volatile unsigned uz = 7, ud = 2;
    printf("%u %u\n", uz / ud, uz % ud);
    return 0;
}
