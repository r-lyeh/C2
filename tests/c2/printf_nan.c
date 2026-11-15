/* printf of infinities and NaNs: C's spellings, and a NaN without its sign on every machine */
#include <stdio.h>
#include <math.h>
int main(void){ volatile double z = 0; double n = z / z; printf("%f %f %g %e %E %G %f %5.2f|\n", n, -n, -n, n, -n, INFINITY, -INFINITY, n); return 0; }
