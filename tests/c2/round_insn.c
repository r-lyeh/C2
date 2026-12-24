/* floor, ceil, trunc (and their f ones) as one instruction: the edge cases */
#include <stdio.h>
#include <math.h>
int main(void) {
    volatile double v[] = {-0.0, 0.0, 0.5, -0.5, 1.5, -1.5, 2.0, -2.0, 1e300, -1e300, 4503599627370497.5, INFINITY, -INFINITY, NAN, 0.99999999999999994, -4.9e-324};
    for (int i = 0; i < 16; i++) { double x = v[i]; float f = x; printf("%g %g %g | %g %g %g | %d\n", floor(x), ceil(x), trunc(x), floorf(f), ceilf(f), truncf(f), signbit(ceil(x)) != 0); }
    printf("%d %g\n", (int)floor(-7), floorf(3) + ceil(2.5f));
}
