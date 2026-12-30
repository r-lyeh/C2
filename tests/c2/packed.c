// __attribute__((packed)), ((aligned(N))): gcc's and clang's layouts, bit-fields too (the expected text is gcc's)
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#define P __attribute__((packed))
#define A(n) __attribute__((aligned(n)))
struct a1 { char c; int i; short s; double d; } P;
struct P a2 { char c; int i; short s; double d; };
struct a3 { char c; int i P; short s; double d; };
struct a4 { char c; P int i; short s; };
struct a5 { char c; int i; } A(16);
struct A(32) a6 { char c; int i; };
struct a7 { char c; int i A(8); char e; };
struct a8 { char c; A(8) int i, j; char e; };
struct a9 { char c; int i; } __attribute__((packed, aligned(4)));
struct a10 { char c; int i A(2); char e; } P;
struct a11 { char c; struct a1 in; int k; };
struct a12 { char c; struct a5 in; int k; } P;
struct a13 { int a : 3; int b : 31; char c; short s : 9; int d : 20; } P;
struct a14 { char x; unsigned a : 5; unsigned long long b : 40; unsigned e : 7; } P;
struct a15 { char x; int a : 5 P; int b : 30 P; int c : 9; };
struct a17 { char c; int i; } __attribute__((aligned));
union u1 { char c[5]; int i; } P;
union u2 { char c[5]; int i; } A(16);
typedef struct { char c; int i; } P t1;
typedef struct { char c; int i; } A(16) t2;
typedef struct P { char c; double d; } t3, *t3p;
struct a18 { char c; struct { char q; int r; }; int z; } P;
struct a19 { char c; int : 0; int x : 5; } P;
struct a20 { short s; char c[3]; int *p; } __attribute__((__packed__));
struct a21 { char a; _Bool b : 1; unsigned short w : 13; unsigned char k : 7; } P;
#define S(t) printf(#t " %d %d\n", (int)sizeof(t), (int)_Alignof(t))
#define O(t, m) printf(" " #m " %d\n", (int)offsetof(t, m))
#define B(t, m) do { t v; memset(&v, 0, sizeof v); v.m = -1; printf(" " #m); for (int i = 0; i < (int)sizeof v; i++) if (((unsigned char *)&v)[i]) printf(" %d:%x", i, ((unsigned char *)&v)[i]); printf(" = %lld\n", (long long)v.m); } while (0)
int main(void) {
S(struct a1); O(struct a1,i); O(struct a1,d); S(struct a2); O(struct a2,d); S(struct a3); O(struct a3,i); O(struct a3,s); O(struct a3,d); S(struct a4); O(struct a4,i); O(struct a4,s);
S(struct a5); S(struct a6); S(struct a7); O(struct a7,i); S(struct a8); O(struct a8,i); O(struct a8,j); S(struct a9); O(struct a9,i); S(struct a10); O(struct a10,i);
S(struct a11); O(struct a11,in); O(struct a11,k); S(struct a12); O(struct a12,in); O(struct a12,k); 
S(struct a13); B(struct a13,a); B(struct a13,b); O(struct a13,c); B(struct a13,s); B(struct a13,d); S(struct a14); B(struct a14,a); B(struct a14,b); B(struct a14,e);
S(struct a15); B(struct a15,a); B(struct a15,b); B(struct a15,c); S(struct a17); S(union u1); S(union u2); S(t1); S(t2); S(t3); S(struct a18); O(struct a18,q); O(struct a18,r); O(struct a18,z);
S(struct a19); B(struct a19,x); S(struct a20); O(struct a20,p); S(struct a21); B(struct a21,b); B(struct a21,w); B(struct a21,k);
return 0; }
