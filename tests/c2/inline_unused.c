// an inline function in a header is compiled when it's called: one calling a function defined nowhere is fine
#include <stdio.h>
#include "inc/inline_unused.h"
int main(void) { printf("%d\n", inline_twice(21)); return 0; }
