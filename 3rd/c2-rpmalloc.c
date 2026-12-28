/*
 * c2-rpmalloc.c: rpmalloc (3rd/rpmalloc: Mattias Jansson's, MIT) for the programs c2 runs: c2 -rpmalloc.
 *
 * Optional: build c2 (or your host) with -DC2_RPMALLOC and this file.  c2.h asks c2_rp_symbol for a program's
 * malloc, calloc, realloc, free...; c2 itself and the host keep the C library's.
 *
 * A program meets both kinds of block: its own, and the C library's (getcwd(NULL, 0), a host's, a DLL's).
 * free and realloc tell them by address: rpmalloc maps memory at multiples of 256 MB, so a table with an entry
 * for each 256 MB of addresses says which are its own.  An entry holds how many of the first bytes are
 * rpmalloc's: all of them, or, of a block with a mapping of its own (many MB), only up to the pointer handed
 * out: past the mapping's end the system may put anything.
 *
 * Not covered: a block of the program's that native code frees or reallocs (a DLL that takes ownership).
 * getline and getdelim, which do so with the program's buffer, are.
 */
#if !defined(_GNU_SOURCE) && !defined(_WIN32)
#define _GNU_SOURCE
#endif
#include <errno.h>
#ifdef _WIN32
#include <malloc.h>
#endif
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- C11's atomics, for MSVC
   (its <stdatomic.h> in C needs /experimental:c11atomics.)  What rpmalloc uses of them, and no more: a plain
   access to a volatile acquires and releases on x86 (/volatile:ms is cl's default there); a store that must be
   seq_cst is an exchange; the rest are the Interlocked intrinsics, full barriers (of 4 and 8 bytes: its one
   atomic_uchar is only loaded and stored). */
#if (defined(_MSC_VER) && !defined(__clang__)) || defined(C2_RP_TEST_ATOMICS)
#define C2_RP_ATOMICS
#include <intrin.h>
typedef volatile unsigned char atomic_uchar;
typedef volatile int atomic_int;
typedef volatile unsigned int atomic_uint;
typedef volatile unsigned long long atomic_ullong;
typedef volatile size_t atomic_size_t;
typedef volatile uintptr_t atomic_uintptr_t;
#define _Atomic(T) T volatile
enum { memory_order_relaxed, memory_order_consume, memory_order_acquire, memory_order_release, memory_order_acq_rel, memory_order_seq_cst };
static __inline unsigned long long c2_rp_xchg(size_t n, volatile void *p, unsigned long long v) {
    if (n == 8) return (unsigned long long)_InterlockedExchange64((volatile long long *)p, (long long)v);
    return (unsigned)_InterlockedExchange((volatile long *)p, (long)v);
}
static __inline unsigned long long c2_rp_add(size_t n, volatile void *p, unsigned long long v) {
    if (n == 8) return (unsigned long long)_InterlockedExchangeAdd64((volatile long long *)p, (long long)v);
    return (unsigned)_InterlockedExchangeAdd((volatile long *)p, (long)v);
}
static __inline unsigned long long c2_rp_or(size_t n, volatile void *p, unsigned long long v) {
    if (n == 8) return (unsigned long long)_InterlockedOr64((volatile long long *)p, (long long)v);
    return (unsigned)_InterlockedOr((volatile long *)p, (long)v);
}
static __inline int c2_rp_cas(size_t n, volatile void *p, void *e, unsigned long long v) {
    if (n == 8) {
        long long was = *(long long *)e, now = _InterlockedCompareExchange64((volatile long long *)p, (long long)v, was);
        if (now == was) return 1;
        *(long long *)e = now;
        return 0;
    }
    long was = *(long *)e, now = _InterlockedCompareExchange((volatile long *)p, (long)v, was);
    if (now == was) return 1;
    *(long *)e = now;
    return 0;
}
#define atomic_load_explicit(p, o) (*(p))
#define atomic_store_explicit(p, v, o) ((o) == memory_order_seq_cst ? (void)c2_rp_xchg(sizeof *(p), (p), (unsigned long long)(v)) : (void)(*(p) = (v)))
#define atomic_exchange_explicit(p, v, o) c2_rp_xchg(sizeof *(p), (p), (unsigned long long)(v))
#define atomic_fetch_add_explicit(p, v, o) c2_rp_add(sizeof *(p), (p), (unsigned long long)(v))
#define atomic_fetch_sub_explicit(p, v, o) c2_rp_add(sizeof *(p), (p), 0ull - (unsigned long long)(v))
#define atomic_fetch_or_explicit(p, v, o) c2_rp_or(sizeof *(p), (p), (unsigned long long)(v))
#define atomic_compare_exchange_strong(p, e, v) c2_rp_cas(sizeof *(p), (p), (e), (unsigned long long)(v))
#define atomic_compare_exchange_strong_explicit(p, e, v, s, f) c2_rp_cas(sizeof *(p), (p), (e), (unsigned long long)(v))
#define atomic_compare_exchange_weak_explicit(p, e, v, s, f) c2_rp_cas(sizeof *(p), (p), (e), (unsigned long long)(v))
#define atomic_thread_fence(o) _mm_mfence()
#if defined(_MSC_VER) || defined(C2_RP_TEST_ATOMICS)
#define _Static_assert(x, why) extern char c2_rp_assert_[(x) ? 1 : -1]      /* (without /std:c11) */
#endif
#endif

/* ---------------------------------------------------------------- whose a block is */
#define RP_CELL ((uintptr_t)1 << 28)                   /* rpmalloc's SPAN_SIZE */
#define RP_CELLS ((size_t)1 << 20)                     /* 48 bits of addresses (4 MB of zeros: only what's used is there) */
static volatile uint32_t rp_cell[RP_CELLS];
#ifndef _WIN32
static void rp_unmapped(void *at, size_t n) {          /* [at, at + n) goes back to the system */
    uintptr_t a = (uintptr_t)at, e = a + n;
    size_t c = a / RP_CELL;
    if (a % RP_CELL) {                                 /* the end of a mapping that starts before it */
        if (c < RP_CELLS && rp_cell[c] > a % RP_CELL) rp_cell[c] = (uint32_t)(a % RP_CELL);
        c++;
    }
    for (; c < RP_CELLS && (uintptr_t)c * RP_CELL < e; c++) if (rp_cell[c]) rp_cell[c] = 0;
}
#endif
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#ifdef _MSC_VER
#pragma comment(lib, "advapi32.lib")                  /* (rpmalloc asks for the right to large pages) */
#endif
static BOOL rp_virtual_free(void *at, SIZE_T n, DWORD how) {
    if (how & MEM_RELEASE) {
        uintptr_t c = ((uintptr_t)at + RP_CELL - 1) / RP_CELL;   /* (the mapping's first span: blocks start only there) */
        if (c < RP_CELLS) rp_cell[c] = 0;
    }
    return VirtualFree(at, n, how);
}
#define VirtualFree rp_virtual_free
#else
#include <sys/mman.h>
static int rp_munmap(void *at, size_t n) { rp_unmapped(at, n); return munmap(at, n); }
#ifdef __linux__
#include <stdarg.h>
static void *rp_mremap(void *at, size_t old, size_t n, int flags, ...) {
    void *to = NULL;
    if (flags & MREMAP_FIXED) { va_list a; va_start(a, flags); to = va_arg(a, void *); va_end(a); }
    if (flags & MREMAP_MAYMOVE) rp_unmapped(at, old);  /* (c2_rp_realloc says again whose it is, moved or not) */
    else if (n < old) rp_unmapped((char *)at + n, old - n);
    return flags & MREMAP_FIXED ? mremap(at, old, n, flags, to) : mremap(at, old, n, flags);
}
#define mremap rp_mremap
#endif
#define munmap rp_munmap
#endif

#define ENABLE_OVERRIDE 0
#undef FORCEINLINE                                     /* (mingw's headers have one) */
#include "rpmalloc/rpmalloc.c"
#undef munmap
#undef mremap
#undef VirtualFree

typedef char rp_span_is_256mb[SPAN_SIZE == RP_CELL ? 1 : -1];

static NOINLINE void rp_mark(void *p) {                /* a pointer its cell doesn't cover yet: a new span */
    size_t c = (uintptr_t)p / RP_CELL, at = (uintptr_t)p % RP_CELL;
    int huge = block_get_span((block_t *)p)->page_type == PAGE_HUGE;
    if (c < RP_CELLS) rp_cell[c] = huge ? (uint32_t)at + 1 : (uint32_t)RP_CELL;
}
static FORCEINLINE int rp_ours(void *p) {
    size_t c = (uintptr_t)p / RP_CELL;
    return c < RP_CELLS && (uintptr_t)p % RP_CELL < rp_cell[c];
}
static FORCEINLINE void *rp_out(void *p) {
    if (EXPECTED(p != NULL) && UNEXPECTED(!rp_ours(p))) rp_mark(p);
    return p;
}

static void *c2_rp_malloc(size_t n) { return rp_out(rpmalloc(n)); }
static void *c2_rp_calloc(size_t c, size_t n) { return rp_out(rpcalloc(c, n)); }
static void c2_rp_free(void *p) {
    if (EXPECTED(rp_ours(p))) rpfree(p);
    else (free)(p);                                    /* (the C library's, or NULL) */
}
static void *c2_rp_realloc(void *p, size_t n) {
    if (p && !rp_ours(p)) return (realloc)(p, n);
    if (p && !n) { rpfree(p); return NULL; }           /* (as glibc and MSVC) */
    void *q = rprealloc(p, n);
    if (!q) { if (p) rp_out(p); return NULL; }         /* (not grown: the old one is still there) */
    return rp_out(q);
}
static char *c2_rp_strndup(const char *s, size_t max) {
    size_t n = 0;
    while (n < max && s[n]) n++;
    char *p = (char *)c2_rp_malloc(n + 1);
    if (p) memcpy(p, s, n), p[n] = 0;
    return p;
}
static char *c2_rp_strdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *)c2_rp_malloc(n);
    return p ? (char *)memcpy(p, s, n) : NULL;
}
static size_t rp_libc_size(void *p) {
#if defined(__GLIBC__)
    extern size_t malloc_usable_size(void *);
    return malloc_usable_size(p);
#elif defined(_WIN32)
    return _msize(p);
#elif defined(__APPLE__)
    extern size_t malloc_size(const void *);
    return malloc_size(p);
#else
    (void)p;
    return 0;
#endif
}
static size_t c2_rp_usable_size(void *p) { return !p ? 0 : rp_ours(p) ? rpmalloc_usable_size(p) : rp_libc_size(p); }
static void *c2_rp_aligned_alloc(size_t al, size_t n) { return rp_out(rpaligned_alloc(al, n)); }
#ifdef _WIN32
static void *c2_rp_win_aligned_malloc(size_t n, size_t al) { return rp_out(rpaligned_alloc(al, n)); }
static void c2_rp_win_aligned_free(void *p) { if (rp_ours(p)) rpfree(p); else _aligned_free(p); }
#else
static int c2_rp_posix_memalign(void **out, size_t al, size_t n) {
    if (al < sizeof(void *) || (al & (al - 1))) return EINVAL;
    void *p = c2_rp_aligned_alloc(al, n);
    if (!p && n) return ENOMEM;
    *out = p;
    return 0;
}
/* the C library grows the buffer it is given: it gets one of its own */
static ssize_t c2_rp_getdelim(char **line, size_t *cap, int end, FILE *f) {
    if (line && cap && *line && rp_ours(*line)) {
        char *p = (char *)(malloc)(*cap ? *cap : 1);
        if (!p) return -1;
        memcpy(p, *line, *cap);
        rpfree(*line);
        *line = p;
    }
    return getdelim(line, cap, end, f);
}
static ssize_t c2_rp_getline(char **line, size_t *cap, FILE *f) { return c2_rp_getdelim(line, cap, '\n', f); }
#endif

/* what a program's `name` is with rpmalloc (NULL: the same as without) */
void *c2_rp_symbol(const char *name) {
    static const struct { const char *name; void *fn; } t[] = {
        {"malloc", (void *)c2_rp_malloc}, {"calloc", (void *)c2_rp_calloc}, {"realloc", (void *)c2_rp_realloc},
        {"free", (void *)c2_rp_free}, {"strdup", (void *)c2_rp_strdup}, {"strndup", (void *)c2_rp_strndup},
        {"aligned_alloc", (void *)c2_rp_aligned_alloc}, {"__c2_usable_size", (void *)c2_rp_usable_size},
#ifdef _WIN32
        {"_strdup", (void *)c2_rp_strdup}, {"_msize", (void *)c2_rp_usable_size},
        {"_aligned_malloc", (void *)c2_rp_win_aligned_malloc}, {"_aligned_free", (void *)c2_rp_win_aligned_free},
#else
        {"memalign", (void *)c2_rp_aligned_alloc}, {"posix_memalign", (void *)c2_rp_posix_memalign},
        {"cfree", (void *)c2_rp_free}, {"malloc_usable_size", (void *)c2_rp_usable_size}, {"malloc_size", (void *)c2_rp_usable_size},
        {"getline", (void *)c2_rp_getline}, {"getdelim", (void *)c2_rp_getdelim},
#endif
    };
    static volatile int up;
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++)
        if (!strcmp(t[i].name, name)) {
            if (!up) { if (rpmalloc_initialize(NULL)) return NULL; up = 1; }
            return t[i].fn;
        }
    return NULL;
}
