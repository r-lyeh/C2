// flags: -gg
// each check's own words, though a function has one way out for all of them: the one that failed, its name, its line, its numbers
#include <stdio.h>
#include <stdlib.h>
struct hero { int hp, slots[4]; };
static int all(struct hero *who, const int *list, int i, int n, long long big) {
    int table[3] = {1, 2, 3}, sum = 0;
    sum += who->hp + list[0];
    sum += table[i] + who->slots[i];
    sum += n << i;
    sum += sizeof(n + who->hp) + (i ? table[i - 1] : table[0]);
    sum += (int)(big + big) + -n;
    sum -= who->slots[n & 3] * n;
    return sum;
}
int main(void) {
    struct hero a = {5, {1, 2, 3, 4}};
    int list[2] = {7, 8};
    printf("%d\n", all(&a, list, 2, 3, 4));
    fflush(stdout);
    return all(&a, list, 1, 1 << 30, 3);
}
