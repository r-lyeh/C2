// bit-fields under #pragma pack(N): side by side, as gcc and clang do it (MSVC's way on Windows: not this)
#include <stdio.h>
#ifndef _WIN32
#define A(n) __attribute__((aligned(n)))
#define P __attribute__((packed))
#define DEF(n) struct p##n { char x; int a : 3; int b : 31; short c : 9; int : 0; int d : 5; long long e : 61; char f; }; union q##n { int i : 5; char c[3]; }; union r##n { int : 9; char c; }; struct s##n { int a : 5 A(4); int b : 5; _Alignas(16) char c; int d; char k : 3; int z : 2; double g; }; struct t##n { char a; long long b : 7; }; struct w##n { char a; int : 0; short b : 3; };
DEF(0)
#pragma pack(1)
DEF(1)
#pragma pack(2)
DEF(2)
#pragma pack(4)
DEF(4)
#pragma pack(8)
DEF(8)
#pragma pack(16)
DEF(16)
#pragma pack()
_Static_assert(sizeof(struct p1) == 18 && _Alignof(struct p1) == 1, "struct p1");
_Static_assert(sizeof(union q1) == 3 && _Alignof(union q1) == 1, "union q1");
_Static_assert(sizeof(union r1) == 2 && _Alignof(union r1) == 1, "union r1");
_Static_assert(sizeof(struct s1) == 16 && _Alignof(struct s1) == 1, "struct s1");
_Static_assert(sizeof(struct t1) == 2 && _Alignof(struct t1) == 1, "struct t1");
_Static_assert(sizeof(struct w1) == 5 && _Alignof(struct w1) == 1, "struct w1");
_Static_assert(sizeof(struct p2) == 18 && _Alignof(struct p2) == 2, "struct p2");
_Static_assert(sizeof(union q2) == 4 && _Alignof(union q2) == 2, "union q2");
_Static_assert(sizeof(union r2) == 2 && _Alignof(union r2) == 1, "union r2");
_Static_assert(sizeof(struct s2) == 18 && _Alignof(struct s2) == 2, "struct s2");
_Static_assert(sizeof(struct t2) == 2 && _Alignof(struct t2) == 2, "struct t2");
_Static_assert(sizeof(struct w2) == 6 && _Alignof(struct w2) == 2, "struct w2");
_Static_assert(sizeof(struct p4) == 20 && _Alignof(struct p4) == 4, "struct p4");
_Static_assert(sizeof(union q4) == 4 && _Alignof(union q4) == 4, "union q4");
_Static_assert(sizeof(union r4) == 2 && _Alignof(union r4) == 1, "union r4");
_Static_assert(sizeof(struct s4) == 24 && _Alignof(struct s4) == 4, "struct s4");
_Static_assert(sizeof(struct t4) == 4 && _Alignof(struct t4) == 4, "struct t4");
_Static_assert(sizeof(struct w4) == 6 && _Alignof(struct w4) == 2, "struct w4");
_Static_assert(sizeof(struct p8) == 24 && _Alignof(struct p8) == 8, "struct p8");
_Static_assert(sizeof(union q8) == 4 && _Alignof(union q8) == 4, "union q8");
_Static_assert(sizeof(union r8) == 2 && _Alignof(union r8) == 1, "union r8");
_Static_assert(sizeof(struct s8) == 32 && _Alignof(struct s8) == 8, "struct s8");
_Static_assert(sizeof(struct t8) == 8 && _Alignof(struct t8) == 8, "struct t8");
_Static_assert(sizeof(struct w8) == 6 && _Alignof(struct w8) == 2, "struct w8");
_Static_assert(sizeof(struct p16) == 24 && _Alignof(struct p16) == 8, "struct p16");
_Static_assert(sizeof(union q16) == 4 && _Alignof(union q16) == 4, "union q16");
_Static_assert(sizeof(union r16) == 2 && _Alignof(union r16) == 1, "union r16");
_Static_assert(sizeof(struct s16) == 48 && _Alignof(struct s16) == 16, "struct s16");
_Static_assert(sizeof(struct t16) == 8 && _Alignof(struct t16) == 8, "struct t16");
_Static_assert(sizeof(struct w16) == 6 && _Alignof(struct w16) == 2, "struct w16");
#endif
int main(void) { puts("ok"); return 0; }
