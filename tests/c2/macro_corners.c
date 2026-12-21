/* the preprocessor: ## in a macro without parameters, #pragma push_macro, `defined` from a macro, an
   apostrophe in what #if leaves out */
#include <stdio.h>
#define hash_hash # ## #
#define mkstr(a) # a
#define in_between(a) mkstr(a)
#define join(c, d) in_between(c hash_hash d)
#define NAME foo ## bar ## 1
#if 0
don't look here: "this isn't closed
#endif
#ifdef NOT_DEFINED
it's 'fine
#else
#define HAS_X (defined(X) && X > 1)
#endif
#define X 2
#if HAS_X
int foobar1 = 5;
#endif
#pragma push_macro("X")
#undef X
#define X 30
int a = X;
_Pragma("push_macro(\"X\")")
#undef X
#pragma pop_macro("X")
int b = X;
#pragma pop_macro("X")
int c = X;
int main(void) { printf("%s %d %d %d %d\n", join(x, y), NAME, a, b, c); return 0; }
