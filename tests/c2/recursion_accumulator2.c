// recursion into a loop, more shapes: through ?: arms, the call first (f(x) + n), and & | ^ (a million deep: loops)
#include <stdio.h>
long sum(long n) { return n == 0 ? 0 : n + sum(n - 1); }                 // ?: arm B
long sum2(long n) { return n ? n + sum2(n - 1) : 0; }                    // ?: arm A
long sum3(long n) { if (n == 0) return 0; return sum3(n - 1) + n; }      // call first
long sum4(long n) { return n == 0 ? 0 : sum4(n - 1) + n * 2 - 1; }       // call first, a chain
int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
unsigned fact(unsigned n) { return n <= 1 ? 1 : fact(n - 1) * n; }
int sub(int n) { if (n == 0) return 100; return sub(n - 1) - n; }        // f - X: acc += -X
unsigned bits(unsigned n) { return n == 0 ? 0 : (1u << (n % 32)) | bits(n - 1); }
unsigned ands(unsigned n) { return n == 0 ? ~0u : ands(n - 1) & (n | 0xf0f0u); }
unsigned xors(unsigned n) { if (!n) return 7; return (n * 2654435761u) ^ xors(n - 1); }
int gcd(int a, int b) { return b == 0 ? a : gcd(b, a % b); }             // a tail call through ?:
int deep(int n) { return n ? deep(n - 1) : 42; }
int nested(int n) { return n <= 0 ? 0 : n % 2 ? 1 + nested(n - 1) : 2 + nested(n - 1); }
int notmine(int n) { return n == 0 ? 0 : n + notmine(n - 1) * 2; }       // the call inside a *: stays
double fsum(int n) { return n == 0 ? 0 : 0.5 + fsum(n - 1); }            // doubles: stays
int divs(int n) { if (n == 0) return 1000; return divs(n - 1) / 2; }     // / isn't one: stays
int main(void) {
    printf("%ld %ld %ld %ld\n", sum(1000000), sum2(1000000), sum3(1000000), sum4(100000));
    printf("%d %u %u %d\n", fib(24), fact(13), fact(12), sub(1000));
    printf("%u %u %u %d %d\n", bits(70), ands(9), xors(100000), gcd(1071, 462), deep(1000000));
    printf("%d %d %g %d\n", nested(100001), notmine(10), fsum(10), divs(5));
    return 0;
}
