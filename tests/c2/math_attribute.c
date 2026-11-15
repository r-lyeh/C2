/* [[math(precise)]]: a function's sin, pow... are runtime/libm.c2's (the same bits everywhere), with or
   without c2 -det; [[math(libc)]]: the C library's, even under -det; [[math(fast)]]: faster ones when
   there are (a warning: none yet, the C library's) */
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
static uint64_t bits(double d) { uint64_t u; memcpy(&u, &d, 8); return u; }
[[math(precise)]] double precise_sin(double x) { return sin(x); }
[[math(precise)]] float precise_powf(float x, float y) { return powf(x, y); }
[[math(libc)]] double libc_sin(double x) { return sin(x); }
int main(void) {
    printf("%016llx\n", (unsigned long long)bits(precise_sin(6381956970095103 * 0x1p797)));   /* the hardest argument to reduce */
    printf("%.9g\n", precise_powf(2.0f, 0.5f));
    printf("%d\n", fabs(libc_sin(1.0) - 0.8414709848078965) < 1e-15);
    return 0;
}
