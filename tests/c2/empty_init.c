// C23: an empty initializer, {}, on a scalar or a pointer: zero (local, global, static)
#include <stdio.h>
int g = {};
int *gp = {};
int main(void) {
    static double s = {};
    int x = {};
    char *p = {};
    printf("%d %d %g %d %d\n", g, gp == 0, s, x, p == 0);
    return 0;
}
