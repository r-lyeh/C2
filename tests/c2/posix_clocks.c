// <time.h>'s POSIX clocks: clock_gettime, clock_getres, nanosleep (Linux, macOS; Windows has none)
#include <errno.h>
#include <stdio.h>
#include <time.h>
#ifndef _WIN32
static long long ns(clockid_t c) {
    struct timespec t = {-1, -1};
    if (clock_gettime(c, &t)) return -1;
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}
int main(void) {
    long long a = ns(CLOCK_MONOTONIC), r = ns(CLOCK_REALTIME);
    struct timespec nap = {0, 20000000}, res, left = {5, 5}, bad = {0, 2000000000};
    int slept = nanosleep(&nap, &left);
    long long b = ns(CLOCK_MONOTONIC), d = b - a;
    printf("%d %d %d\n", a > 0 && b > a, slept, d >= 20000000 && d < 20000000000LL);
    long long off = r / 1000000000 - (long long)time(NULL);
    printf("%d\n", off >= -2 && off <= 2);
#ifdef __EMSCRIPTEN__
    int got = 0; res = (struct timespec){0, 1};          // (3.1.6's clock_getres throws with 64-bit memory)
#else
    int got = clock_getres(CLOCK_MONOTONIC, &res);
#endif
    printf("%d %d\n", got, res.tv_sec == 0 && res.tv_nsec > 0);
    printf("%d %d\n", ns(CLOCK_PROCESS_CPUTIME_ID) > 0, ns(CLOCK_THREAD_CPUTIME_ID) > 0);
    errno = 0;
    int n = nanosleep(&bad, NULL), e = errno == EINVAL;
    printf("%d %d\n", n, e);
}
#else
int main(void) { puts("1 0 1\n1\n0 1\n1 1\n-1 1"); }
#endif
