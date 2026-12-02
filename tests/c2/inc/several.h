#pragma once
typedef struct { int x, y; } Point;
int twice(int v);
Point point_add(Point a, Point b);
extern int calls;
