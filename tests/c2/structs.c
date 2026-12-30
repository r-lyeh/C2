// flags: --structs
// c2 --structs: each struct as packed C, its gaps as members, before main()  (c2 -C: skipped: it prints nothing there)
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
typedef struct { float x, y, z; } vec3;
enum kind { ORC, ELF };
struct item { char name[13]; short n; double weight; };
struct hero {
    char alive;
    double hp;
    vec3 pos;
    uint8_t level;
    struct item bag[2];
    enum kind k;
    unsigned a : 3, b : 5, : 0, c : 9;
    long long big : 40;
    char tail;
    int (*cb)(const char *s, struct hero *h);
    struct { char q; int w; } in[2], *pin;
    union { char uc; double d; struct { short s; void *p; }; };
    const char *const *names;
    struct hero *next;
    int (*rows)[4];
};
union u { char five[5]; int i; };
struct flex { int n; char c; double data[]; };
struct empty1 { char a, b; };
#pragma pack(push, 2)
struct pk { char a; int b; char c; };
#pragma pack(pop)
struct al { char a; _Alignas(16) int v; };
struct tight { double d; int a, b; };

struct b1 { int a : 1; char c; unsigned b : 31; short s : 5; short t : 12; char d; };
struct b2 { bool f : 1; bool g : 1; uint64_t x : 33; uint64_t y : 31; unsigned char z : 7; };
struct b3 { char c; int : 4; int q : 3; int : 0; char r : 2; long long w : 60; };
struct b4 { unsigned short a : 9; unsigned short b : 9; unsigned char e; unsigned int h : 24; unsigned int g : 8; };
union b5 { int i : 5; char c[3]; };
struct b6 { struct b1 in; char x; union b5 u; long l; };
struct n1 { char a; struct { char b; struct { short c; double d; } deep; } mid[2]; char e; };
struct n2 { char a; struct n1 *p; void (*f)(struct n1 *, int); const volatile int *const q; short s[3][5]; };
int main(void) { puts("main"); return 0; }
