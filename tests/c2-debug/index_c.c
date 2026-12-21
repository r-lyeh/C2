// flags: -gg
// c2 -gg, C: an index outside an array whose length its type says
#include <stdio.h>
int grid[4][3];
int cell(int x, int y) { return grid[y][x]; }
int main(void) {
    printf("%d\n", cell(2, 3));
    printf("%d\n", cell(3, 0));
    return 0;
}
