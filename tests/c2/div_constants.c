/* `/` and `%` by a constant, compiled as multiplications and shifts: against the same division by a variable */
#include <stdio.h>
typedef unsigned u; typedef long long L; typedef unsigned long long U;
static volatile int vi; static volatile u vu; static volatile L vl; static volatile U vU; static int bad, count;
#define I(d) { vi = d; if (x / (d) != x / vi || x % (d) != x % vi) bad++, printf("%d by %d: %d %d\n", x, d, x / (d), x % (d)); count++; }
#define W(d) { vu = d; if (y / (d) != y / vu || y % (d) != y % vu) bad++, printf("%u by %u: %u %u\n", y, d, y / (d), y % (d)); count++; }
#define J(d) { vl = d; if (l / (d) != l / vl || l % (d) != l % vl) bad++, printf("%lld by %lld: %lld %lld\n", l, (L)(d), l / (d), l % (d)); count++; }
#define K(d) { vU = d; if (m / (d) != m / vU || m % (d) != m % vU) bad++, printf("%llu by %llu: %llu %llu\n", m, (U)(d), m / (d), m % (d)); count++; }
static void ints(int x) {
    I(2) I(-2) I(3) I(-3) I(5) I(-5) I(6) I(-6) I(7) I(-7) I(10) I(-10) I(12) I(-12) I(16) I(-16) I(25) I(-25)
    I(60) I(-60) I(100) I(-100) I(127) I(-127) I(128) I(-128) I(641) I(-641) I(1000) I(-1000) I(1024) I(-1024)
    I(3600) I(-3600) I(10000) I(-10000) I(65535) I(-65535) I(65536) I(-65536) I(65537) I(-65537)
    I(86400) I(-86400) I(1000000007) I(-1000000007) I(1073741824) I(-1073741824) I(2147483647) I(-2147483647)
    I(-2147483647 - 1)
}
static void unsigneds(u y) {
    W(2u) W(3u) W(5u) W(6u) W(7u) W(10u) W(12u) W(16u) W(25u) W(60u) W(100u) W(127u) W(128u) W(641u) W(1000u)
    W(1024u) W(3600u) W(10000u) W(65535u) W(65536u) W(65537u) W(86400u) W(1000000007u) W(1073741824u)
    W(2147483647u) W(2147483648u) W(2147483649u) W(4294967294u) W(4294967295u) W(3000000000u)
}
static void longs(L l) {
    J(2ll) J(-2ll) J(4ll) J(-4ll) J(32ll) J(-32ll) J(65536ll) J(-65536ll) J(2147483648ll) J(-2147483648ll)
    J(4294967296ll) J(-4294967296ll) J(1099511627776ll) J(-1099511627776ll)
    J(4611686018427387904ll) J(-4611686018427387904ll) J(7ll) J(-1000000007ll) J(-9223372036854775807ll - 1)
}
static void ulongs(U m) {
    K(2ull) K(8ull) K(4096ull) K(2147483648ull) K(4294967296ull) K(8589934592ull) K(9223372036854775808ull)
    K(10ull) K(18446744073709551615ull)
}
int main(void) {
    static const U edge[] = {0, 1, 2, 6, 7, 8, 9, 10, 99, 100, 101, 0x3fffffff, 0x7ffffffe, 0x7fffffff, 0x80000000, 0x80000001, 0xfffffffe, 0xffffffff,
                             0x100000000, 0x7fffffffffffffff, 0x8000000000000000, 0x8000000000000001, -1ull, -2ull, -7ull, -100ull};
    U s = 88172645463325252ull;
    for (int i = 0; i < 3000; i++) {
        s ^= s << 13, s ^= s >> 7, s ^= s << 17;
        U v = i < (int)(sizeof edge / sizeof *edge) ? edge[i] : i % 3 ? s >> (i % 64) : s;
        ints((int)v), unsigneds((u)v), longs((L)v), ulongs(v);
    }
    printf("%d divisions, %d wrong\n", count, bad);
    return 0;
}
