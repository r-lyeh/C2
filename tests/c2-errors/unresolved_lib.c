// c2 -C: skipped (there the C compiler's linker reports it)
// a library's header without its library: how to name it
#include "inc/Nowhere3/init.h"
int main(void) { return Nowhere_Init(0) + Nowhere_Quit(); }
