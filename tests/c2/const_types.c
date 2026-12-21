// constant expressions in static initializers, enums, array sizes: computed in their C types, as at run time
// (unsigned division, comparison and shifts, 32-bit wrap, float rounding), not all as 64-bit signed integers
#include <stdio.h>
static unsigned a = ~0u >> 1, b = (0u - 1) / 2; static double c = 18446744073709551615ull, d = (float)0.1, e = 0.1f + 0.2f, f = 1 / 3.0f; static int g = -1 > 0u, h = (1 ? -1 : 0u) > 0, i = sizeof(int) - 5 > 0; static long long j = -1u, k = 0xffffffff * 2, l = 1 << 31, m = (unsigned char)300 - 1u - 50, n = -1 / 2u; enum { A = ~0u / 3 }; static int arr[~0u / 1000000000];
int main(void) { printf("%u %u %.17g %.17g %.17g %.17g %d %d %d %lld %lld %lld %lld %lld %d %zu\n", a, b, c, d, e, f, g, h, i, j, k, l, m, n, A, sizeof arr / 4);
 switch (4294967295u) { case -1: puts("one"); break; default: puts("other"); } }
