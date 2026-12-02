// #pragma once by the file, not the spelling: once/sub/../a.h is once/a.h (vkfast.h was included twice)
#include "once/a.h"
#include "once/sub/b.h"
#include "./once/../once/a.h"
#include <stdio.h>
int main(void) { printf("%d\n", once_twice(ONCE_VALUE)); return 0; }
