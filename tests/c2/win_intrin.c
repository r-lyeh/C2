/* <intrin.h> on Windows: MSVC's intrinsics that c2 has (sqlite3.c asks for it).  Elsewhere: what they give */
#include <stdio.h>
#ifdef _WIN32
#include <intrin.h>
#pragma intrinsic(_byteswap_ulong)
int main(void) {
    volatile int n = 5;
    volatile long long m = 1;
    unsigned at = 0;
    unsigned long long hi, lo = _umul128(1ull << 63, 6, &hi);
    printf("%x %x %llx\n", _byteswap_ushort(0x1234), _byteswap_ulong(0x12345678), _byteswap_uint64(0x123456789abcdef0ull));
    printf("%d %d %d\n", _InterlockedExchangeAdd(&n, 3), _InterlockedIncrement(&n), _InterlockedCompareExchange(&n, 1, 9));
    printf("%lld %lld\n", _InterlockedExchangeAdd64(&m, 1ll << 40), m);
    printf("%d %u %llu %llu %u\n", _BitScanReverse(&at, 80), at, hi, lo, __popcnt(255));
    printf("%x %llx %d\n", _rotl(0x80000001u, 4), _rotr64(1, 4), n);
    _ReadWriteBarrier(); _mm_mfence();
    return 0;
}
#else
int main(void) { printf("3412 78563412 f0debc9a78563412\n5 9 9\n1 1099511627777\n1 6 3 0 8\n18 1000000000000000 1\n"); return 0; }
#endif
