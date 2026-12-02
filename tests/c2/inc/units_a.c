/* a C file of tests/c2/units.c2's program: plain C, its own static helper */
#include "units.h"
int calls;
static int helper(int v) { return v * 2; }
int twice(int v) { calls++; return helper(v); }
Point point_add(Point a, Point b) { Point p = {a.x + b.x, a.y + b.y}; return p; }
