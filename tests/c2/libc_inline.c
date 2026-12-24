/* strlen, strcpy, strcat, strcmp with literals, memcpy, memmove and memset of a few bytes: done in place.
   shape: lens calls strlen at most 0 times
   shape: load calls memcpy at most 0 times
   shape: which calls strcmp at most 4 times */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define P(e) printf("%d ", (int)(e))
static size_t lens(void) { return strlen("") + strlen("hello\n") * 10 + strlen("a\0bc") * 100 + strlen("x" "yz") * 1000; }
static unsigned load(const void *p) { unsigned v; memcpy(&v, p, 4); return v; }
static double bits(unsigned long long v) { double d; memcpy(&d, &v, sizeof d); return d; }
static int which(const char *s) { return !strcmp(s, "apple") ? 1 : !strcmp(s, "ant") ? 2 : !strcmp(s, "") ? 3 : strcmp(s, "\xff") == 0 ? 4 : 0; }
struct S { char tag; short a; int b; double c; };
static int side;
static char *next(char *p) { side++; return p; }
int main(void) {
    char b[80], c[80];
    P(lens()); P(load("\1\2\3\4") == 0x04030201 || load("\1\2\3\4") == 0x01020304); printf("%g\n", bits(0x3ff8000000000000ull));
    for (int n = 0; n < 12; n++) {                      /* each literal length around the store sizes, the bytes after it kept */
        memset(b, '#', sizeof b); b[79] = 0;
        switch (n) {
        case 0: strcpy(b, ""); break; case 1: strcpy(b, "1"); break; case 2: strcpy(b, "12"); break; case 3: strcpy(b, "123"); break;
        case 4: strcpy(b, "1234"); break; case 5: strcpy(b, "12345"); break; case 6: strcpy(b, "123456"); break; case 7: strcpy(b, "1234567"); break;
        case 8: strcpy(b, "12345678"); break; case 9: strcpy(b, "123456789"); break; case 10: strcpy(b, "1234567890abcdef"); break;
        default: strcpy(b, "1234567890abcdef\x80\xff-1234567890abcdef-end"); break;
        }
        for (char *q = b; *q; q++) if (*q & 0x80) printf("%d ", (unsigned char)*q), *q = '?';
        printf("%s|%c%c %zu; ", b, b[strlen(b) + 1], b[strlen(b) + 2], strlen(b));
    }
    puts("");
    char *q = strcat(strcat(strcpy(next(b), "one"), ", two"), "");
    P(q == b); P(side); puts(b);
    P(which("apple")); P(which("ant")); P(which("")); P(which("\xff")); P(which("b")); P(which("applf"));
    P(strcmp("b", "a") > 0); P(strcmp("a", "b") < 0); P(strcmp("\x80", "a") > 0); P(strcmp("", "a") < 0); P(strcmp("ab", "a") > 0); puts("");
    struct S s = {'t', -2, 3, 4.5}, t; memcpy(&t, &s, sizeof t); s.b = 9; memmove(&s.a, &t.a, 2);
    printf("%c %d %d %g %d\n", t.tag, t.a, t.b, t.c, s.b);
    strcpy(c, "0123456789"); memmove(c + 1, c, 9); puts(c); strcpy(c, "0123456789"); memmove(c, c + 1, 9); puts(c);
    float f = 1.5f; int i; memcpy(&i, &f, 4); i += 1 << 23; memcpy(&f, &i, 4); printf("%g\n", f);
    memset(c, 0, 13); memset(c + 2, 'z', 5); memset(&i, -1, 4); printf("%d%s%d %s %d\n", c[0], "", c[1], c + 2, i);
    char (*fn)(void) = NULL; (void)fn; size_t (*len)(const char *) = strlen; P(len("four"));
    const char *lit = "abc"; P(strlen(lit)); P(strlen("abc" + 1)); P(strlen(&"abcd"[2])); puts("");
    return 0;
}
