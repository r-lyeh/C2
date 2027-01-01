// flags: -g
// what a frame shows: a declaration that a case skips, the same name in two blocks, arrays and structs, a for's own
#include <stdio.h>
struct point { int x, y; };
static int deep(int *p, int n) {
    int before = n * 2;
    switch (n) {
        int skipped[4]; struct point never;
        case 1: never.x = 1; return never.x + skipped[0];
        case 3: {
            int same = 1;
            { int same = 2; before += same; }
            for (int k = 0, top = 5; k < top; k++) { long in = k; before += (int)in; }
            return *p + same;
        }
    }
    return before;
}
static void swap(struct point *a, int *b) { int t = a->x; a->x = *b; *b = t; }
int main(void) {
    struct point at = {3, 4};
    int list[3] = {7, 8, 9}, last = list[2], calls = deep(list, 0) + deep(list, 3);
    swap(&at, &last);
    printf("%d %d %d\n", at.x, last, calls);
    fflush(stdout);
    return deep(NULL, at.x - 6);
}
