// flags: --stats --stats-code --stats-data
// (c2 -C: skipped: --stats is the c2 tool's)
// c2 --stats, --stats-code, --stats-data: reports on stderr when the program ends (times vary: only the counts are checked)
#include <stdio.h>
int counter = 3;
static int hidden;
double table[100];
static int twice(int x) { return 2 * x; }
int main(void) { printf("%d\n", twice(counter) + hidden); return 0; }
