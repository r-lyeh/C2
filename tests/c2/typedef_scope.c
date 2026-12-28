/* A typedef in a block is that block's (ufbx's sorting macros): another function's, a sibling's and an inner one of the same name are others */
#include <stdio.h>
typedef int outer;
#define LAST(type, out, items, count) do { typedef type item_t; const item_t *all = (items); *(out) = all[(count) - 1]; } while (0)
static int first(void) { typedef int T; T a = 7; return a; }
static float again(void) { typedef float T; typedef T *P; T a = 0.5f; P p = &a; return *p; }
struct T { char c[3]; };
static int size(int n) {
    typedef char T;
    for (int i = 0; i < 1; i++) { typedef struct { int a[5]; } T; n += (int)sizeof(T); }
    if (n) { typedef short T; n += (int)sizeof(T); } else { typedef double T; n += (int)sizeof(T); }
    switch (n) { default: { typedef long long T; n += (int)sizeof(T); } }
    return n + (int)sizeof(T);
}
int main(void) {
    int i, ints[] = {1, 2, 3};
    double d, doubles[] = {1.5, 2.5};
    LAST(int, &i, ints, 3);
    LAST(double, &d, doubles, 2);
    printf("%d %g %d %g %d\n", i, d, first(), again(), size(0));
    typedef outer outer;
    outer x = 1;
    { typedef double outer; { typedef char outer; printf("%d ", (int)sizeof(outer)); } printf("%d ", (int)sizeof(outer)); outer x = 2.5; printf("%g ", x); }
    printf("%d %d %d\n", (int)sizeof(outer), x, (int)sizeof(struct T));
    return 0;
}
typedef float T;                                        /* the file's own, after all of them */
T last(void) { return (T)0.25; }
