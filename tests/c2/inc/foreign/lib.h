/* a library's header, read as a C compiler would: found through -I as <foreign/lib.h> (tests/c2/foreign_header.c2) */
#ifndef FOREIGN_LIB_H
#define FOREIGN_LIB_H
#include <stddef.h>                      /* the C standard's: C²'s own, whatever -I says */
#include <stdint.h>
#include <setjmp.h>                      /* its jmp_buf type only */
#include <threads.h>                     /* a standard header C² doesn't have: left out */

#if defined __has_attribute
#  define FOREIGN_HAS_ATTR(x) __has_attribute(x)   /* (as glibc's __glibc_has_attribute) */
#else
#  define FOREIGN_HAS_ATTR(x) 0
#endif
#if FOREIGN_HAS_ATTR(__noinline__) || !FOREIGN_HAS_ATTR(__noinline__)
#  define FOREIGN_OK 1
#endif

struct foreign_span { int64_t start, length; };
struct foreign_span { int64_t start, length; };    /* defined again, the same: C23 allows it */

typedef struct { int kind; char pad[60]; } foreign_event;
typedef char foreign_check[sizeof(foreign_event) == sizeof(((foreign_event *)NULL)->pad) + 4 ? 1 : -1];

typedef __SIZE_TYPE__ foreign_size;
typedef struct { jmp_buf env; } foreign_guard;

extern int foreign_library_global;        /* in the library: never used, so never looked for */
int foreign_library_function_with_a_rather_long_name_of_more_than_sixty_three_characters(int x);

static inline int64_t foreign_span_end(const struct foreign_span *s) { return s->start + s->length; }
static inline int foreign_unused(void) { return foreign_library_function_with_a_rather_long_name_of_more_than_sixty_three_characters(1); }
static inline int foreign_twice(int x) { return x * 2; }
static inline int foreign_quad(int x) { return foreign_twice(foreign_twice(x)); }   /* one used by another */
#endif
