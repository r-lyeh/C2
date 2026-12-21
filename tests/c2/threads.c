// <threads.h> and _Thread_local: threads racing on an atomic counter and a mutex's, each thread's own copy of a
// thread-local (from its first value), a condition variable's queue, tss destructors, call_once, a recursive
// and a timed mutex, thrd_exit, detach, and malloc/free on every thread
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <stdatomic.h>
#include <time.h>

enum { N = 4, ROUNDS = 50000 };
atomic_int hits;
int locked_hits;
mtx_t m;
_Thread_local int mine = 100;
_Thread_local char tag[16] = "main";

thrd_t main_id;
static int count(void *arg) {
    int id = (int)(long)arg;
    if (thrd_equal(thrd_current(), main_id)) return -100000;   // (a thread of its own)
    snprintf(tag, sizeof tag, "worker %d", id);
    for (int i = 0; i < ROUNDS; i++) {
        hits++;
        mtx_lock(&m);
        locked_hits++;
        mtx_unlock(&m);
        mine++;
        char *p = malloc(8 + i % 64);                 // (every thread's malloc, at once)
        p[0] = (char)i;
        free(p);
    }
    static _Thread_local int calls;                    // (a static thread-local: each thread's too)
    calls++;
    return mine - 100 + calls * 1000 + id + (int)strlen(tag);
}

// a queue of numbers from one thread to another, under a mutex, with a condition variable
mtx_t qm;
cnd_t qc;
int queue[16], qn, done;
static int producer(void *arg) {
    (void)arg;
    for (int i = 1; i <= 1000; i++) {
        mtx_lock(&qm);
        while (qn == 16) cnd_wait(&qc, &qm);
        queue[qn++] = i;
        cnd_broadcast(&qc);
        mtx_unlock(&qm);
    }
    mtx_lock(&qm);
    done = 1;
    cnd_broadcast(&qc);
    mtx_unlock(&qm);
    return 0;
}
static int consumer(void *arg) {
    long *sum = arg;
    for (;;) {
        mtx_lock(&qm);
        while (!qn && !done) cnd_wait(&qc, &qm);
        if (!qn && done) { mtx_unlock(&qm); return 0; }
        *sum += queue[--qn];
        cnd_broadcast(&qc);
        mtx_unlock(&qm);
    }
}

tss_t key;
atomic_int freed;
static void drop(void *p) { freed++; free(p); }
once_flag once = ONCE_FLAG_INIT;
int inits;
static void init(void) { inits++; }
static int keyed(void *arg) {
    call_once(&once, init);
    int *v = malloc(sizeof *v);
    *v = (int)(long)arg;
    tss_set(key, v);
    return *(int *)tss_get(key) * 10;
}

static int leaves(void *arg) { (void)arg; thrd_exit(7); }
static int sleeper(void *arg) {
    struct timespec d = {0, 1000000};
    thrd_sleep(&d, NULL);
    *(atomic_int *)arg = 1;
    return 0;
}
mtx_t held;
static int try_held(void *arg) {
    (void)arg;
    struct timespec at;
    timespec_get(&at, TIME_UTC);
    at.tv_nsec += 20000000;
    if (at.tv_nsec >= 1000000000) at.tv_sec++, at.tv_nsec -= 1000000000;
    return mtx_trylock(&held) * 10 + mtx_timedlock(&held, &at);   // busy, then timed out
}

int main(void) {
    main_id = thrd_current();
    mtx_init(&m, mtx_plain);
    thrd_t t[N];
    for (int i = 0; i < N; i++) thrd_create(&t[i], count, (void *)(long)i);
    int sum = 0;
    for (int i = 0; i < N; i++) { int r; thrd_join(t[i], &r); sum += r; }
    printf("atomic %d, locked %d, results %d, main's own: %d %s\n", hits, locked_hits, sum, mine, tag);

    mtx_init(&qm, mtx_plain);
    cnd_init(&qc);
    long got[2] = {0, 0};
    thrd_t p, c[2];
    thrd_create(&p, producer, NULL);
    for (int i = 0; i < 2; i++) thrd_create(&c[i], consumer, &got[i]);
    thrd_join(p, NULL);
    for (int i = 0; i < 2; i++) thrd_join(c[i], NULL);
    printf("queue: %ld (500500)\n", got[0] + got[1]);

    tss_create(&key, drop);
    for (int i = 0; i < N; i++) thrd_create(&t[i], keyed, (void *)(long)(i + 1));
    sum = 0;
    for (int i = 0; i < N; i++) { int r; thrd_join(t[i], &r); sum += r; }
    printf("tss: %d, destructors %d, call_once %d\n", sum, freed, inits);

    int r = 0;
    thrd_create(&t[0], leaves, NULL);
    thrd_join(t[0], &r);
    atomic_int woke = 0;
    thrd_create(&t[1], sleeper, &woke);
    thrd_detach(t[1]);
    while (!woke) thrd_yield();
    mtx_t rec;
    mtx_init(&rec, mtx_recursive);
    int again = mtx_lock(&rec) + mtx_lock(&rec) + mtx_unlock(&rec) + mtx_unlock(&rec);
    mtx_init(&held, mtx_timed);
    mtx_lock(&held);
    int busy;
    thrd_create(&t[2], try_held, NULL);
    thrd_join(t[2], &busy);
    mtx_unlock(&held);
    printf("thrd_exit %d, detached woke %d, recursive %d, held: busy then timed out %d\n", r, (int)woke, again,
           busy == thrd_busy * 10 + thrd_timedout);
    printf("current %d\n", thrd_equal(thrd_current(), main_id));
    mtx_destroy(&m), mtx_destroy(&qm), mtx_destroy(&rec), mtx_destroy(&held), cnd_destroy(&qc);
    return 0;
}
