/* a function's address is the same wherever it comes from: code, a table, a static, the function itself, the host's
   qsort; and with an offset */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef int (*fn)(int);
static int later(int);
static int twice(int x) { return 2 * x; }
int inc(int x) { return x + 1; }
static int self(int x) { static fn first; if (!first) first = self; return x ? first == self && self(x - 1) : 1; }
static fn table[] = {twice, inc, later, self, 0};
static struct { const char *name; fn f; } named[] = {{"twice", twice}, {"inc", inc}, {"later", later}};
static char *mid = (char *)inc + 3;
static fn *second = &table[1];
static fn pick(int k) { switch (k) { case 0: return twice; case 1: return inc; case 2: return later; default: return self; } }
static int by_value(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static int (*order)(const void *, const void *) = by_value;
static int is(fn a, fn b) { return a == b; }
static int later(int x) { return x - 1; }
extern int inc(int);
int main(void) {
    int n = 0;
    for (int k = 0; k < 4; k++) n += table[k] == pick(k);
    for (int k = 0; k < 3; k++) n += named[k].f == pick(k);
    printf("%d of 7\n", n);
    printf("%d %d %d %d\n", is(twice, table[0]), is(twice, inc), *second == inc, &inc == inc);
    printf("%d %d\n", mid - (char *)inc == 3, mid == (char *)table[1] + 3);
    printf("%d %d\n", (uintptr_t)later == (uintptr_t)table[2], self(5));
    fn copy[4]; memcpy(copy, table, sizeof copy);
    int x = 10; for (int k = 0; k < 3; k++) x = copy[k](x);
    printf("%d\n", x);
    int v[] = {5, 3, 9, 1};
    qsort(v, 4, sizeof *v, order); printf("%d %d %d %d\n", v[0], v[1], v[2], v[3]);
    qsort(v, 4, sizeof *v, by_value); printf("%d %d\n", v[0], order == by_value);
    fn cond = n > 3 ? twice : inc; printf("%d %d\n", cond == twice, !cond);
    return 0;
}
