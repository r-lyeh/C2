// flags: -g
// c2 -g: locals kept in registers for speed have their last values in the report, each type's
#include <stdio.h>
int main(void) {
    int table[4] = {1, 2, 3, 4}, sum = 0, *p = table;
    double total = 0.5;
    short down = 3;
    unsigned char wraps = 250;
    for (long i = 0; i < 9; i++) {
        sum += table[i & 3];
        total *= 2;
        down -= 2;
        wraps += 2;
        if (i == 6) p = NULL;
        sum += *p;
    }
    return sum;
}
