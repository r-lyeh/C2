// a header's static functions (compiled when used), each with its own enum { B }: B is the block's
#include <stdio.h>
#include "inc/enum_in_static.h"
int main(void) { printf("%d %d\n", ha(1), hb(1)); return 0; }
