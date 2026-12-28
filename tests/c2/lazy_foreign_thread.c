// C2_set_lazy(): a program that starts no thread itself, called by eight that its host starts while its main() runs: each
// function's first call can come from any of them, and from several at once.  (c2 -C: skipped: it embeds c2)
#include <stdio.h>
#include <stdlib.h>
#include <threads.h>
struct C2;
struct C2 *C2_new(void);
void C2_delete(struct C2 *);
void C2_set_lazy(struct C2 *, int), C2_set_jobs(struct C2 *, int);
int C2_add_function(struct C2 *, const char *, void *);
const char *C2_compile(struct C2 *, const char *, const char *);
int C2_run_main(struct C2 *, int, char **);
enum { THREADS = 8 };
static thrd_t t[THREADS];
static int (*callback)(int);
static int other(void *who) { return callback((int)(long long)who); }
static void begin(int (*f)(int)) { callback = f; for (int i = 0; i < THREADS; i++) thrd_create(&t[i], other, (void *)(long long)i); }
static int end(void) { int r = 0, n; for (int i = 0; i < THREADS; i++) thrd_join(t[i], &n), r += n; return r; }
int main(void) {
    char *source = malloc(1 << 18), *at = source;
    for (int i = 0; i < 300; i++) at += sprintf(at, "static double f%d(double x) { for (int i = 0; i < 9; i++) x = x * 0.5 + i + %d; return x; }\n", i, i);
    at += sprintf(at, "static double all(void) { double s = 0;\n");
    for (int i = 0; i < 300; i++) at += sprintf(at, "s = f%d(s);\n", i);
    sprintf(at, "return s; }\nstatic int called(int who) { return all() == all(); }\n"
                "int main(void) { begin(called); double s = all(); int n = end(); return n == 8 && s == all() ? 0 : 1; }\n");
    int bad = 0;
    for (int k = 0; k < 5; k++) {
        struct C2 *c2 = C2_new();
        C2_set_lazy(c2, 1), C2_set_jobs(c2, 1);
        C2_add_function(c2, "void begin(int (*callback)(int who));", (void *)begin);
        C2_add_function(c2, "int end(void);", (void *)end);
        const char *errors = C2_compile(c2, "threads.c", source);
        if (*errors) { puts(errors); return 1; }
        bad += C2_run_main(c2, 0, NULL);
        C2_delete(c2);
    }
    puts(bad ? "wrong" : "ok");
    free(source);
    return bad;
}
