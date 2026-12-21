/* functions with big locals, on a thread whose stack nothing has touched yet: Windows gives a stack out one
   page at a time, so each must be touched on the way (they crashed there).  And big arguments by value:
   arm64's instructions add 4095 to the stack pointer at most */
#include <stdio.h>
#include <string.h>
#include <threads.h>
struct big { int a[5000]; };
struct mid { int a[1100]; };
static int once(int n) { char a[60000]; a[n] = 1; a[n + 1] = 2; return a[n] + a[n + 1]; }
static int deep(int d) { char a[9000]; a[0] = (char)d; return d == 0 ? 0 : deep(d - 1) + a[0]; }
static int small(int d) { char a[3000], b[600]; if (d == 0) return 0; b[1] = 1; a[d] = 1; return small(d - 1) + a[d] + b[1]; }
static int vla(int n) { int t = 0; for (int i = 0; i < 5; i++) { char a[n * (i + 1)]; a[0] = 1; char b[17]; b[0] = 1; t += a[0] + b[0]; } return t; }
static int grow(int d) { char a[d * 700 + 10]; if (d == 0) return 0; int r = grow(d - 1); a[0] = 1; return r + a[0]; }
static struct big make(int k) { struct big b; b.a[k] = k; b.a[4999] = 1; return b; }
static int take(struct big b, int k, struct mid m, struct big c) { b.a[0] = 3; return b.a[k] + b.a[4999] + b.a[0] + m.a[1099] + c.a[2500]; }
static int work(void *p) {
    int *r = p;
    struct mid m; struct big c;
    m.a[1099] = 40, c.a[2500] = 500;
    r[0] = once(0), r[1] = deep(60), r[2] = small(200), r[3] = vla(50000), r[4] = vla(1) + vla(4081) + vla(4096);
    r[5] = grow(60), r[6] = take(make(77), 77, m, c);
    return 0;
}
int main(void) {
    for (int round = 0; round < 2; round++) {
        thrd_t t; int r[7] = {0};
        thrd_create(&t, work, r); thrd_join(t, NULL);
        for (int i = 0; i < 7; i++) printf("%d ", r[i]);
        printf("\n");
    }
    return 0;
}
