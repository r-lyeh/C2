/* x86's rol and test: rotations by a constant and by a variable, and what only looks like one; branches on x & y */
#include <stdio.h>
#include <stdint.h>
static uint32_t r7(uint32_t x) { return x << 7 | x >> 25; }
static uint32_t r7r(uint32_t x) { return (x >> 25) + (x << 7); }
static uint64_t r13(uint64_t x) { return x << 13 ^ x >> 51; }
static uint32_t rn(uint32_t x, int n) { return x << n | x >> (32 - n); }
static uint64_t rn64(uint64_t x, unsigned n) { return x << n | x >> (64 - n); }
static uint32_t right(uint32_t x, int n) { return x >> n | x << (32 - n); }
static uint32_t two(uint32_t x, uint32_t y) { return x << 7 | y >> 25; }
static uint32_t not25(uint32_t x) { return x << 7 | x >> 24; }
static int32_t sgn(int32_t x) { return (int32_t)((uint32_t)x << 7) | x >> 25; }
static uint32_t half(uint64_t x) { return (uint32_t)(x << 7 | x >> 25); }
static uint8_t r8(uint8_t x) { return x << 3 | x >> 5; }
static uint32_t kept(uint32_t x, uint32_t *k) { uint32_t a = x << 9, b = x >> 23; *k = a + b * 3; return a | b; }
static uint32_t changed(uint32_t x) { uint32_t a = x << 9; x += 5; return a | x >> 23; }
static int tests(unsigned x, uint64_t y, const unsigned char *p, const int *q) {
    int s = 0;
    if (x & 16) s += p[0]; else s -= q[0];
    if (!(x & 0x80000000u)) s = s * 3 + q[1];
    if (y & 0x8000000000000000ull) s ^= p[1] * 7; else if (y & 0xffffffff00000000ull) s += 1000;
    if (y & x) s = s * 5 - 1;
    if ((y & 0xffffffffull) == 0) { s += 31; s *= 3; }
    if (p[2] & 128) { s -= 9; s *= 7; }
    if (p[3] & 1) return s;
    if (q[2] & -256) { s += q[2]; s ^= 5; }
    while (x & 7) { x--; s += x; }
    int m = x & 0xf0; if (m) s += m;                   /* (the and's result is needed) */
    return s;
}
int main(void) {
    static const uint64_t v[] = {0, 1, 0x80000000u, 0xdeadbeefu, 0x8000000000000001ull, 0x123456789abcdef0ull, ~0ull, 23};
    unsigned char p[][4] = {{1, 2, 128, 0}, {255, 254, 127, 1}, {7, 9, 200, 2}}; int q[][3] = {{5, 6, 256}, {-1, -2, 255}, {100, 200, -5}};
    for (int i = 0; i < 8; i++) {
        uint32_t x = (uint32_t)v[i], k; uint64_t y = v[i];
        printf("%x %x %llx %x %x %x %x %x %x ", r7(x), r7r(x), (unsigned long long)r13(y), two(x, ~x), not25(x), sgn(x), half(y), r8(x), changed(x));
        k = 0; x = kept(x, &k); printf("%x %x |", x, k);
        for (int n = 1; n < 32; n += 10) printf(" %x %llx %x", rn(x, n), (unsigned long long)rn64(y, n * 2), right(x, n));
        for (int j = 0; j < 3; j++) printf(" %d", tests((unsigned)y, v[7 - i], p[j], q[j]));
        puts("");
    }
    return 0;
}
