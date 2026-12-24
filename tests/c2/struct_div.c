/* the C library's functions which return a small struct */
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    div_t d = div(-17, 5); ldiv_t l = ldiv(100, 7); lldiv_t q = lldiv(-9000000000LL, 7);
    printf("%d %d %ld %ld %lld %lld\n", d.quot, d.rem, l.quot, l.rem, q.quot, q.rem);
    return 0;
}
