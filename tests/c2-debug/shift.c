// flags: -gg
// c2 -gg, C: a shift by as many bits as there are
#include <stdio.h>
int bit(int n) { return 1 << n; }
int main(void) {
    printf("%d\n", bit(4));
    printf("%d\n", bit(32));
    return 0;
}
