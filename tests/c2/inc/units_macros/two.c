#if defined(BOX) || defined(CLIP) || defined(MODE)
#error only one.c has these
#endif
#ifdef INNER
#error a header says so, not included here yet
#endif
#include <stdio.h>
#include <limits.h>
#include "shared.h"
static struct { int w; } BOX = {5};
static int MODE = 40;
int CLIP(int v) { return v + EXTRA; }
#undef INNER
#define INNER 3
int two(int v) { return CLIP(v) + BOX.w + MODE + SCALE(v) + helper(v) + STEP + (NULL == 0) + (INT_MAX > 5) + (EOF == -1); }
