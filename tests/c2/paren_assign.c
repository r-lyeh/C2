/* (x) = 1 sets x, as x = 1 does: no "used uninitialized" (a macro's; ufbx.h's ufbxi_bit_cast) */
#include <stdio.h>
#define SET(x, v) ((x) = (v))
#define GET(p, x) ((*(p) < 128) ? ((x) = *(p)), 1 : read2((p), (int *)&(x)))
static int read2(const unsigned char *p, int *x) { *x = p[0] + p[1]; return 2; }
int main(void) {
    int a, b, c, d;
    unsigned char buf[] = {200, 7};
    (a) = 1;
    ((b)) = 2;
    SET(c, 3);
    int n = GET(buf, d);
    printf("%d %d %d %d %d\n", a, b, c, d, n);
    return 0;
}
