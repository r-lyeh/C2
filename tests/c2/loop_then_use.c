// flags: -g
// a value of the loop's used after it, with one known only then (MIR moved that use to before the loop)
#include <stdio.h>
typedef struct { void **var; int **a; long hdr; } B;
static B bound[4]; static int nb;
void *cin_(void *c, long hdr, int *a) { return (char *)a + hdr; }
void *f(void *var, long hdr) {
    for (int i = 0; i < nb; i++)
        if (bound[i].var == var) return cin_(NULL, hdr, *bound[i].a);
    return NULL;
}
int main(void) { int x = 5; int *px = &x; void *k[4]; for (int i = 0; i < 3; i++) bound[nb++] = (B){(void **)&k[i], &px, 1}; 
  printf("%d %d %d\n", f(&k[3], 0) == NULL, f(&k[1], 4) == (void *)((char *)&x + 4), f(&k[0], 0) == (void *)&x); return 0; }
