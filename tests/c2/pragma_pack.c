// #pragma pack(N), push/pop, and MSVC's __pragma(pack(...)) spelling: layouts as gcc and MSVC give them
#include <stdio.h>
#include <stddef.h>
__pragma(pack(push, 1))
struct A { char c; int i; double d; };
#pragma pack(push, 2)
struct B { char c; int i; long long l; };
#pragma pack(pop)
struct C { char c; short s; int i; };
#pragma pack(pop)
struct D { char c; int i; };
#pragma pack(4)
struct E { char c; double d; };
#pragma pack()
struct F { char c; double d; };
#define PACKED_BEGIN __pragma(pack(push, 1))
#define PACKED_END __pragma(pack(pop))

int main(void) {
    printf("A %zu %zu %zu\n", sizeof(struct A), offsetof(struct A, i), offsetof(struct A, d));
    printf("B %zu %zu %zu\n", sizeof(struct B), offsetof(struct B, i), offsetof(struct B, l));
    printf("C %zu %zu\n", sizeof(struct C), offsetof(struct C, i));
    printf("D %zu %zu\n", sizeof(struct D), offsetof(struct D, i));
    printf("E %zu %zu\n", sizeof(struct E), offsetof(struct E, d));
    printf("F %zu %zu\n", sizeof(struct F), offsetof(struct F, d));
    struct A a = {1, 2, 3.5}; printf("%d %d %g\n", a.c, a.i, a.d);
    return 0;
}
