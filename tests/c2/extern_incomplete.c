// a global declared extern with a union not yet defined, its address taken, then the union and the
// global defined (c2 -C's output is written this way, and c2 reads it back); and #line naming one
// file many times (each is the same file, not another one)
#include <stdint.h>
#include <stdio.h>
extern union u_msg msg;
extern union u_num num;
static void *where(void) { return &msg; }
#line 100 "elsewhere.c"
union u_msg { uint8_t b[6]; int64_t a_; double d_; } msg = {{104, 101, 108, 108, 111, 0}};
#line 200 "elsewhere.c"
union u_num { int64_t a_; double d_; } num = {.d_ = 2.5};
#line 300 "elsewhere.c"
int _str0 = 7, __c2_ginit0 = 8;                        // the compiler's own kind of names: still the program's
int main(void) {
    printf("%s %s %g %d %d %d\n", (char *)where(), (char *)msg.b, num.d_, __LINE__, _str0, __c2_ginit0);
    puts("a literal, after _str0");
    return 0;
}
