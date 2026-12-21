#include "include-001.h"
#ifdef INCLUDE_001_INC2
# error "invalid include order"
#endif
#ifndef INCLUDE_001_INC1
# error "invalid include order"
#endif
OK
