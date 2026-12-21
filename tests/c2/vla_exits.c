/* a variable-length array gives its stack back however its block is left: 8000 arrays of 100 KB */
#include <stdio.h>
#include <string.h>
int len(void) { return 100000; }
long run(int mode) { long t = 0; int n = 0;
  for (int i = 0; i < 500; i++) { char a[len()]; memset(a, 1, sizeof a); t += a[i];
    { char b[len() / 2]; b[0] = 1; t += b[0]; if (mode == 0) continue; if (mode == 1) goto next; if (mode == 3) switch (i & 1) { case 0: { char c[len()]; c[1] = 2; t += c[1]; break; } default: break; } }
    t++; next:; }
again:; { char z[len()]; z[5] = 1; t += z[5]; if (++n < 500) goto again; }
  return t; }
int main(void) { for (int m = 0; m < 4; m++) printf("%ld\n", run(m)); return 0; }
