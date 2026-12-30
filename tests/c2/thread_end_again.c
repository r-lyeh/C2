// compiles after C2_thread_end(), on the same thread: it makes its tables again.  Some functions kept pointers into the old,
// freed ones and wrote there: a damaged heap, a crash or a malloc that fails, later on.  (c2 -C: skipped: it embeds c2)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct C2;
struct C2 *C2_new(void);
void C2_delete(struct C2 *), C2_thread_end(void), C2_set_debug(struct C2 *, int);
const char *C2_compile(struct C2 *, const char *, const char *), *C2_backtrace(void);
int C2_run_main(struct C2 *, int, char **);
#define N 600
static char *mine[N];
int main(void) {
    const char *source =
        "#define twice(x) ((x) + (x))\n"
        "struct v { float x, y; };\n"
        "v v_add(v a, v b) [[operator+]] { return (v){a.x + b.x, a.y + b.y}; }\n"
        "int sum(int a, int b = 2, int c = 3) { return a + b + c; }\n"
        "T most(T a, T b) { return a > b ? a : b; }\n"
        "int main() { v a = {1, 2}; a = a + a; int k = most(sum(1), sum(1, 4)); return k + (int)a.y; }\n";
    int bad = 0;
    for (int i = 0; i < 12; i++) {
        struct C2 *c2 = C2_new();
        C2_set_debug(c2, i & 1);
        const char *err = C2_compile(c2, "a.c2", source);
        if (*err) { puts(err); return 1; }
        if (C2_run_main(c2, 0, NULL) != 12) bad++;
        C2_backtrace();
        C2_delete(c2);
        C2_thread_end();
        for (int k = 0; k < N; k++) {                  /* what it freed, taken: a write there shows */
            size_t n = 64u << (k % 12);
            if (mine[k]) { for (size_t j = 0; j < n; j++) if (mine[k][j] != (char)k) { bad++; break; } }
            else mine[k] = (char *)malloc(n), memset(mine[k], k, n);
        }
    }
    puts(bad ? "damaged" : "ok");
    return 0;
}
