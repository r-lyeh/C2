// plain char is signed on every target (as on x86-64; ARM64 Linux's C compilers make it unsigned):
// a byte above 127 compares and converts the same everywhere, also in c2 -C's output
#include <limits.h>
#include <stdio.h>
_Static_assert(CHAR_MIN == -128 && CHAR_MAX == 127, "char: -128..127");
#ifdef __CHAR_UNSIGNED__
#error "char is unsigned"
#endif
char bytes[] = "\xC8\x7F";
int to_int(char c) { return c; }
int main(void) {
    char c = (char)200;
    unsigned char u = (unsigned char)c;
    int n = 0;
    for (char *p = bytes; *p; p++) n += *p < 0;            /* one byte above 127 */
    printf("%d %d %d %d %d\n", c, u, to_int(bytes[0]), (char)-1 < 0, n);
    return 0;
}
