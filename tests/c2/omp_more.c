// parallel loops around everything else: narrow and wide counters, their types' last values, globals in a
// reduction, static and block-scoped names, switch and do inside, an if before, an empty loop, <omp.h>
#include <stdio.h>
#include <omp.h>
#ifdef _OPENMP
#error no
#endif
static int glob; int tp;
int f(int n) { int r = 0;
#pragma omp parallel for reduction(+:r)
  for (int i = 0; i < n; i++) { static int calls; int k = i; k++; r += k; (void)calls; }
  return r; }
int main(int argc, char **argv) {
  int s = 0; struct Loc { int a; }; enum { E1 = 5 }; const char *nm = "x"; float ff = 1.5f; _Bool b = 1; long double ld = 2.0L;
#pragma omp parallel for reduction(+:s)
  for (int i = 0; i < 10; i++) { struct Loc l = {i}; s += l.a + E1; }
#pragma omp parallel for reduction(+:s,glob)
  for (int i = 0; i < 10; i++) { s += i; glob += 1; }
#pragma omp parallel for reduction(+:s)
  for (int i = 0; i < argc * 10; i++) s += (int)(ff * 2) + b + (int)ld + nm[0] + (argv[0] != 0);
#pragma omp parallel for reduction(+:s)
  for (int i = 0; i < 0; i++) s += 1;
#pragma omp parallel for reduction(+:s)
  for (int i = 0; i < 10; i++) { switch (i) { case 1: s += 3; break; case 2: { s += 4; } default: s++; } do { s++; } while (0); if (i & 1) s += 2; else s -= 1; }
#pragma omp parallel
  {
#pragma omp for
    for (int i = 0; i < 5; i++) { }
#pragma omp single
    s += 7;
  }
  if (s > 0)
#pragma omp parallel for
    for (int i = 0; i < 3; i++) ;
  else s = 0;
  unsigned long long big = 0;
#pragma omp parallel for reduction(^:big)
  for (unsigned long long i = 0xFFFFFFFFFFFFFFF0ull; i < 0xFFFFFFFFFFFFFFFFull; i++) big ^= i;
  int cnt = 0;
#pragma omp parallel for reduction(+:cnt)
  for (int i = 2147483600; i <= 2147483640; i += 3) cnt++;
#pragma omp parallel for reduction(+:cnt)
  for (unsigned char c = 0; c < 250; c += 10) cnt++;
  printf("%d %d %d %llx %d\n", s, glob, f(100), big, cnt); return 0; }
