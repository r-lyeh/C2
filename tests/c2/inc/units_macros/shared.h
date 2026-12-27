#ifndef SHARED_H
#define SHARED_H
#include "inner.h"
#define SCALE(v) ((v) * INNER)
#define STEP 100000
#define EXTRA 7
static int helper(int v) { return SCALE(v) + 1; }
#endif
