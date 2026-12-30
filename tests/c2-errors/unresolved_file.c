// c2 -C: skipped (there the C compiler's linker reports it)
// a header's function whose .c isn't in the command: which one
#include "inc/adder.h"
int main(void) { return adder_add(1, 2); }
