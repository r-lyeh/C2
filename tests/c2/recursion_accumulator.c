// return X + f(args) / X * f(args): recursion into a loop, with an accumulator
#include <stdio.h>
int fib(int n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); }
long sum(long n) { if (n == 0) return 0; return n + sum(n - 1); }          // a million deep: a loop now
unsigned fact(unsigned n) { if (n <= 1) return 1; return n * fact(n - 1); }  // wraps, as the calls would
int mix(int a, int b) { if (b == 0) return a; return a * 2 - 1 + mix(b, b - 1); }
int sub(int n) { if (n == 0) return 7; return n - 1 + sub(n - 1); }
int prod(int n, int m) { if (n == 0) return m; return n % 5 * 3 * prod(n - 1, m); }
int cast(int n) { if (n == 0) return 0; return (int)-n + cast(n - 1); }       // (int)-n: a cast, not a minus
int addr(int n) { int *p = &n; if (n == 0) return 1; return *p + addr(n - 1); }   // stays a call
int both(int n) { if (n < 2) return 1; if (n & 1) return 2 + both(n - 1); return both(n - 1) * 3; }   // the + one: a loop
int two(int n) { if (n < 2) return 1; if (n & 1) return 2 + two(n - 1); return 3 * two(n - 1); }   // + and *: neither
int deep(int n) { if (n == 0) return 0; return 1 + deep(n - 1) * 2; }       // the call is inside a *: not this shape
long walk(const char *s) { if (!*s) return 0; return (*s == 'a') + walk(s + 1); }
int main(void) {
    printf("%d %ld %u %u %d\n", fib(25), sum(1000000), fact(12), fact(20), mix(3, 4));
    printf("%d %d %d %d %d %d %d %ld\n", sub(10), prod(4, 2), cast(5), addr(5), both(6), two(6), deep(5), walk("banana"));
    return 0;
}
