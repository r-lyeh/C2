// flags: -g=!inc/*
// -g for the program's own files: a library's functions aren't in the call stack, and run as without it
#include <stdio.h>
#include "inc/left_out.h"
static int mine(const int *v) { int n = 3; return lib_sum(v, n); }
int main(void) {
    int list[3] = {1, 2, 3};
    printf("%d\n", lib_each(list, 2, mine));
    fflush(stdout);
    return lib_each((const int *)16, 1, mine);
}
