#include "other.h"
#include <stdio.h>
void two(void) {
#ifdef KEPT
    puts("KEPT?");
#endif
    puts(NAME);
}
