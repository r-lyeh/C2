// flags: -v
// c2 -v: the line, the #include chain, and where a missing header was looked for (c2 -C: skipped: -v is the c2 tool's)
#include "headers/missing_inner.h"
int main(void) { return 0; }
