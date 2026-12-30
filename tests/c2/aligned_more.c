// more of aligned.c: a macro as N, after the name or before the type, structs, a struct completed later
#include <stdio.h>
#include <stdint.h>
#define CACHE_LINE 64
#define AL __attribute__((aligned(CACHE_LINE)))
#define M(p, n) (int)((uintptr_t)(p) % (n))
int a1 AL; static int a2 AL = 5, a3[3] AL = {1, 2, 3}, AL a4; AL static const char *s1 = "x"; extern int a5 AL; int a5 = 7; int a6; 
struct AL line { int v[3]; }; struct line l1, l2[2]; typedef struct { char c; } AL tl; tl t1; 
struct fwd f1; struct fwd { char c; } __attribute__((aligned(128)));
__attribute__((noinline, aligned(32))) int fn(struct line *p, int k) { AL int a; int b AL = k, c[3] AL = {0}; struct line in = *p, arr[2]; tl q; a = b; c[0] = a; arr[1] = in;
  printf("%d %d %d %d %d %d %d\n", M(&a, 64), M(&b, 64), M(c, 64), M(&in, 64), M(arr, 64), M(&q, 64), (int)sizeof arr); for (int i = 0; i < 2; i++) { int z AL = i; c[1] += *&z + M(&z, 64); } return c[0] + c[1] + arr[1].v[0]; }
int main(void) { l1.v[0] = 3; printf("%d %d %d %d %d %d\n", M(&a1, 64), M(&a2, 64), M(a3, 64), M(&a4, 64), M(&s1, 64), M(&a5, 64));
  printf("%d %d %d %d %d %d\n", M(&l1, 64), M(l2, 64), M(&t1, 64), M(&f1, 128), (int)sizeof l2, (int)sizeof t1); printf("%d %s %d %d\n", a2 + a3[2] + a5, s1, fn(&l1, 4), fn(&l1, 1)); return 0; }
