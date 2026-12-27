#ifdef BOX
#error another file of the program has it
#endif
#ifdef MAIN_HAS_TWO
#error only main reads that
#endif
#include "shared.h"
#include <stdio.h>
#include <limits.h>
#define BOX 8
#define CLIP(v) ((v) > 100 ? 100 : (v))
#define MODE 1
#undef EXTRA
#undef NULL
#define NULL ((void *)1)
#pragma push_macro("STEP")
#undef STEP
#define STEP 1000
static int step = STEP;
#pragma pop_macro("STEP")
int one(int v) { return CLIP(v) + BOX + SCALE(v) + helper(v) + MODE + step + STEP + (NULL != 0) + (EOF == -1); }
