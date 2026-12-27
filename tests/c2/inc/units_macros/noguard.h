#include "inner.h"
typedef struct { int a, b; } pair;
enum { FOUR = 4 };
static const int tab[] = {1, 2, 3};
static int both(pair p) { return p.a * 10 + p.b; }
#define TWICE(v) ((v) * 2)
