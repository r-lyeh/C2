// c2 -i: skipped (no machine code to find the crash in)
// c2 -C: skipped (a C compiler's program: no c2 to report it)
// a crash calls the program's own __on_crash(func, file, line) instead of c2's report
#include <stdio.h>
void __on_crash(const char *func, const char *file, int line) {
    printf("crashed in %s\n", func);
}
int sum(int *p) {                               // big enough not to be inlined into main
    int s = 0;
    s += p[0] * 1; if (s > 1000) printf("%d\n", s);
    s += p[1] * 2; if (s > 1000) printf("%d\n", s);
    s += p[2] * 3; if (s > 1000) printf("%d\n", s);
    s += p[3] * 4; if (s > 1000) printf("%d\n", s);
    s += p[4] * 5; if (s > 1000) printf("%d\n", s);
    s += p[5] * 6; if (s > 1000) printf("%d\n", s);
    s += p[6] * 7; if (s > 1000) printf("%d\n", s);
    s += p[7] * 8; if (s > 1000) printf("%d\n", s);
    s += p[8] * 9; if (s > 1000) printf("%d\n", s);
    s += p[9] * 10; if (s > 1000) printf("%d\n", s);
    s += p[10] * 11; if (s > 1000) printf("%d\n", s);
    s += p[11] * 12; if (s > 1000) printf("%d\n", s);
    s += p[12] * 13; if (s > 1000) printf("%d\n", s);
    s += p[13] * 14; if (s > 1000) printf("%d\n", s);
    s += p[14] * 15; if (s > 1000) printf("%d\n", s);
    s += p[15] * 16; if (s > 1000) printf("%d\n", s);
    s += p[16] * 17; if (s > 1000) printf("%d\n", s);
    s += p[17] * 18; if (s > 1000) printf("%d\n", s);
    s += p[18] * 19; if (s > 1000) printf("%d\n", s);
    s += p[19] * 20; if (s > 1000) printf("%d\n", s);
    s += p[20] * 21; if (s > 1000) printf("%d\n", s);
    s += p[21] * 22; if (s > 1000) printf("%d\n", s);
    s += p[22] * 23; if (s > 1000) printf("%d\n", s);
    s += p[23] * 24; if (s > 1000) printf("%d\n", s);
    return s;
}
int main(void) {
    int a[24] = {1};
    printf("%d\n", sum(a));
    return sum(NULL);
}
