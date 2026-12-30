// C2_interrupt(): a program that never ends, on another thread, stopped from this one; its call stack read on the way.
// C2_thread_end() after it.  (c2 -C: skipped: it embeds c2)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <stdatomic.h>
struct C2;
struct C2 *C2_new(void);
void C2_delete(struct C2 *), C2_set_debug(struct C2 *, int), C2_set_hook(void (*)(int, void *), int, void *), C2_thread_end(void);
void C2_runtime(struct C2 *, int);
void *C2_thread(void);
void C2_interrupt(void *);
const char *C2_compile(struct C2 *, const char *, const char *), *C2_backtrace(void);
void *C2_get(struct C2 *, const char *);
const char *C2_guard(struct C2 *, void (*)(void *), void *);
static void *_Atomic who;
static atomic_int times;
static void hook(int event, void *ud) {
    if (event != 16) puts("another event");
    times++;
    puts(strstr(C2_backtrace(), "spin") && strstr(C2_backtrace(), "forever.c:5") ? "in spin(), called by run()" : C2_backtrace());
    abort();                                           /* (back to C2_guard) */
}
static void go(void *run) { who = C2_thread(); ((void (*)(void))run)(); puts("not here"); }
static int work(void *unused) {
    struct C2 *c2 = C2_new();
    C2_set_debug(c2, 1), C2_runtime(c2, 0);
    const char *err = C2_compile(c2, "forever.c", "volatile int n;\nvoid spin(void) {\n    for (;;) n++;\n}\nvoid run(void) { spin(); }\n");
    if (*err) puts(err);
    err = C2_guard(c2, go, C2_get(c2, "run"));
    printf("%.24s\n", err);
    C2_delete(c2);
    C2_thread_end();
    return 0;
}
int main(void) {
    C2_set_hook(hook, 16 /* C2_HOOK_INTERRUPT */, NULL);
    for (int i = 0; i < 2; i++) {
        thrd_t t;
        who = NULL;
        thrd_create(&t, work, NULL);
        while (!who) thrd_yield();
        thrd_sleep(&(struct timespec){0, 20000000}, NULL);
        C2_interrupt(who);
        thrd_join(t, NULL);
    }
    printf("%d\n", (int)times);
    return 0;
}
