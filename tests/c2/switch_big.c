/* A switch of more cases than one jump table takes (sqlite's parser): several tables */
#include <errno.h>
#include <stdio.h>
#define C(n) case n: r += k * ((n) % 7 + 1); if ((n) % 5) break; /* else on to the next */
#define C8(n) C(n) C(n + 1) C(n + 2) C(n + 3) C(n + 4) C(n + 5) C(n + 6) C(n + 7)
#define C64(n) C8(n) C8(n + 8) C8(n + 16) C8(n + 24) C8(n + 32) C8(n + 40) C8(n + 48) C8(n + 56)
static int f(int k) {
    int r = 0;
    switch (k) { C64(-10) C64(60) C64(130) C64(200) C64(270) C64(340) default: r = -1; }
    return r;
}
static int unix_error(int e) {                          /* (<errno.h>'s, as constants) */
    switch (e) {
    case EACCES: case EBUSY: case EINTR: case ENOLCK: case ETIMEDOUT: return 1;
    case ECONNRESET: case EADDRINUSE: case EOVERFLOW: case ENOTSUP: return 2;
    }
    return 0;
}
int main(void) {
    unsigned long long s = 0;
    for (int i = -20; i < 420; i++) s = s * 31 + (unsigned)f(i);
    printf("%llu\n%d %d %d\n", s, unix_error(ETIMEDOUT), unix_error(ECONNRESET), unix_error(0));
    return 0;
}
