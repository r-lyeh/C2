// flags: -gg
// c2 -gg, C: a signed overflow
#include <stdio.h>
int area(int w, int h) { return w * h; }
int main(void) {
    printf("%d\n", area(30000, 40000));
    printf("%d\n", area(60000, 40000));
    return 0;
}
