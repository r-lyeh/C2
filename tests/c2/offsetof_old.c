// &((T *)0)->m: offsetof's old spelling, in constant expressions (<winnt.h>'s FIELD_OFFSET in a C_ASSERT)
#include <stdio.h>
typedef struct { int a; struct { char b; double c[4]; } in; } S;
#define FIELD_OFFSET(type, field) ((long)(long long)&(((type *)0)->field))
#define C_ASSERT(e) typedef char __C_ASSERT__[(e) ? 1 : -1]
C_ASSERT(FIELD_OFFSET(S, in.c[2]) == 32);
enum { OFF = FIELD_OFFSET(S, in.b) };
static char room[FIELD_OFFSET(S, in.c)];
int main(void) { printf("%d %ld %d\n", OFF, FIELD_OFFSET(S, in.c[2]), (int)sizeof room); return 0; }
