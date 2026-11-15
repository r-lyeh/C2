// flags: -det
/* c2 -det: an integer division by zero crashes on ARM too (its divide gives 0) */
#include <stdio.h>
int main(int argc, char **argv) {
    (void)argv;
    volatile int zero = argc - 1;
    printf("%d\n", 7 / zero);
    return 0;
}
