// flags: -gg
// c2 -gg, C: arithmetic that fits, that C defines (unsigned wraps, a short's ++) or that everyone writes (1 << 31),
// isn't stopped
#include <limits.h>
#include <stdio.h>
unsigned hash(const char *s) { unsigned h = 5381; while (*s) h = h * 33 + (unsigned char)*s++; return h; }
int cast(int n) { if (n == 0) return 0; return (int)-n + cast(n - 1); }
int main(void) {
    int big = INT_MAX, low = INT_MIN, n = 31;
    long long most = LLONG_MAX, least = LLONG_MIN;
    unsigned u = UINT_MAX;
    short s = SHRT_MAX;
    unsigned char c = 255;
    s++, c++, u++;
    big--, big++, low++, low--, most--, most++, least++, least--;
    printf("%d %d %u %d %d\n", s, c, u, big, low);
    printf("%lld %lld %d %lld\n", most + least, least + most, big + low, (long long)big * big);
    printf("%lld %lld %lld\n", 3037000499LL * 3037000499LL, (long long)low * low, least * 1);
    printf("%d %d %lld %u\n", 1 << n, low >> n, 1LL << (n + n), hash("hello, world"));
    printf("%d %d\n", -big, cast(5));
    return 0;
}
