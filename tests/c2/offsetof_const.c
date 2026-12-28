/* offsetof is a constant: in an array's size, an enum, a case, a _Static_assert */
#include <stddef.h>
#include <stdio.h>
typedef struct item { char *z; int n; } item;
typedef struct list { int n; unsigned a; struct { int k; item one[3]; } in; item more[]; } list;
#define SIZE(N) (offsetof(list, more) + (N) * sizeof(item))
enum { AT = offsetof(list, a), DEEP = offsetof(list, in.one[2].n) };
static char bytes[offsetof(list, in)];
_Static_assert(offsetof(list, a) == 4, "a");
int main(void) {
    union { list s; unsigned char b[SIZE(1)]; } u;
    u.b[0] = 1;
    switch (4) { case offsetof(list, a): printf("a\n"); }
    printf("%d %d %d %d\n", AT, DEEP, (int)sizeof bytes, (int)(sizeof u - offsetof(list, more)));
    return 0;
}
