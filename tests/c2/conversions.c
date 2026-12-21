/* every conversion from an integer type through a second to a third: a variable's, a parameter's, one in memory.
   (unsigned short)c, c a signed char of -31, was -31: found by tests/fuzz.py */
#include <stdio.h>
typedef signed char sc; typedef unsigned char uc; typedef short s; typedef unsigned short us; typedef int i;
typedef unsigned u; typedef long long ll; typedef unsigned long long ull;
static ull h = 1;
static void m(ull v) { h = (h ^ v) * 1099511628211ull; }
#define F(A, X, Y) static Y f_##A##_##X##_##Y(A p) { return (X)p; } \
    static ll k_##A##_##X##_##Y(A *p) { Y v = (X)*p; m(v < (A)3); m((X)*p > (Y)5); m((double)(X)*p * 2 + 0.5 < 0); return (ll)((ull)v + (ull)(*p ? (X)*p : (Y)1)); }
#define R(A, X, Y) { A a = (A)v; m(f_##A##_##X##_##Y(a)); m(k_##A##_##X##_##Y(&a)); }
#define THIRD(M, A, X) M(A, X, sc) M(A, X, uc) M(A, X, s) M(A, X, us) M(A, X, i) M(A, X, u) M(A, X, ll) M(A, X, ull)
#define SECOND(M, A) THIRD(M, A, sc) THIRD(M, A, uc) THIRD(M, A, s) THIRD(M, A, us) THIRD(M, A, i) THIRD(M, A, u) THIRD(M, A, ll) THIRD(M, A, ull)
SECOND(F, sc) SECOND(F, uc) SECOND(F, s) SECOND(F, us) SECOND(F, i) SECOND(F, u) SECOND(F, ll) SECOND(F, ull)
#define RUN(A) static void run_##A(ll v) { SECOND(R, A) printf("%s %lld: %llx\n", #A, v, h); }
RUN(sc) RUN(uc) RUN(s) RUN(us) RUN(i) RUN(u) RUN(ll) RUN(ull)
int main(void) {
    static const ll v[] = {0, 1, -1, -31, 127, 128, 255, 256, -129, 32767, 32768, -32769, 65535, 65536, 2147483647, 2147483648ll,
                           -2147483647 - 1, -2147483649ll, 4294967295ll, 4294967296ll, -4294967297ll};
    signed char c = -31;
    printf("%d %u %lld\n", (unsigned short)c, (unsigned)c, (long long)(unsigned)c);
    for (int k = 0; k < (int)(sizeof v / sizeof *v); k++) run_sc(v[k]), run_uc(v[k]), run_s(v[k]), run_us(v[k]), run_i(v[k]), run_u(v[k]), run_ll(v[k]), run_ull(v[k]);
    return 0;
}
