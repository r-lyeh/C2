// C2_thread_end() gives back all that a thread's compiles took: 24 threads, one after another, and the process no bigger
// (measured where there's a /proc).  (c2 -C: skipped: it embeds c2)
#include <stdio.h>
#include <threads.h>
struct C2;
struct C2 *C2_new(void);
void C2_delete(struct C2 *), C2_thread_end(void);
const char *C2_compile(struct C2 *, const char *, const char *);
static double mb(void) {
    long all, used = 0;
    FILE *f = fopen("/proc/self/statm", "r");
    if (f) { if (fscanf(f, "%ld %ld", &all, &used) != 2) used = 0; fclose(f); }
    return used * 4096.0 / 1048576;
}
static int work(void *unused) {
    struct C2 *c2 = C2_new();
    const char *err = C2_compile(c2, "a.c2", "int add(int a, int b) { return a + b; }");
    if (*err) puts(err);
    C2_compile(c2, "b.c2", "int add(int a, int b) { return c; }");
    C2_delete(c2);
    C2_thread_end();
    return 0;
}
int main(void) {
    double first = 0;
    for (int i = 0; i < 24; i++) {
        thrd_t t;
        thrd_create(&t, work, NULL);
        thrd_join(t, NULL);
        if (i == 7) first = mb();
    }
    double more = mb() - first;
    if (more > 20) printf("%.0f MB more\n", more); else puts("ok");
    return 0;
}
