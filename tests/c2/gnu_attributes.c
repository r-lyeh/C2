/* GNU C: cleanup, constructor, destructor; several names, a macro, every way out of a block */
#include <stdio.h>
#include <stdlib.h>
static void freep(char **p) { printf("free %s\n", *p); free(*p); }
static void done(int *n) { printf("done %d\n", *n); }
#define AUTO __attribute__((__cleanup__(freep)))
#define P(x) x
static char *dup_(const char *s) { char *r = malloc(20); snprintf(r, 20, "%s", s); return r; }
int f(int k) {
    AUTO char *a = dup_("a"), *b = dup_("b");
    int n __attribute__((cleanup(done))) = 7, m = 8;
    for (int i = 0; i < 3; i++) { P(int q __attribute__((cleanup(done))) = i;) if (i == 1) continue; if (i == k) break; m++; }
    if (k == 5) return m + n;
    n = 1;
    return n;
}
static void __attribute__((constructor)) c1(void) { printf("c1\n"); }
void c2(void) __attribute__((constructor, destructor));
void c2(void) { printf("c2\n"); }
int main(void) { printf("%d\n", f(5)); printf("%d\n", f(0)); return 0; }
