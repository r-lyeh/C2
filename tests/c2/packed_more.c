// more of packed.c: unnamed bit-fields, unions, aligned members, both at once; each field written and read back
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#define A(n) __attribute__((aligned(n)))
#define P __attribute__((packed))
#define DEF(n) struct p##n { char x; int a : 3; int b : 31; short c : 9; int : 0; int d : 5; long long e : 61; char f; }; union q##n { int i : 5; char c[3]; }; union r##n { int : 9; char c; }; struct s##n { int a : 5 A(4); int b : 5; _Alignas(16) char c; int d; char k : 3; int z : 2; double g; }; struct t##n { char a; long long b : 7; }; struct w##n { char a; int : 0; short b : 3; };
DEF(0)
struct v1 { int a : 5; int b : 6 A(8); char c; int d : 3 P, e : 30 P; } ; struct v2 { char c; int a : 5 A(2); int b : 7; } P;  struct v3 { char a; _Alignas(8) char b; struct { char q; int r; } in A(16); char e; } P;
struct v4 { char c; P int a, b; int d; }; struct v5 { char c; A(2) int a; }; struct v6 { char c; int *p P; int *q; }; struct v7 { char c; int arr[3] P; char d; short e; };
union v8 { char c; int i P; short s; }; struct v9 { char c; long long a : 60; } P; struct v10 { char c : 7; long long a : 64; char d; } P; struct v11 { char c; double d; } A(4); struct v12 { char c; short s; } __attribute__((__aligned__(sizeof(double)), __packed__));
#define S(t) printf(#t " %d %d\n", (int)sizeof(t), (int)_Alignof(t))
#define O(t, m) printf(" " #m " %d\n", (int)offsetof(t, m))
#define B(t, m) do { t v; memset(&v, 0, sizeof v); v.m = -1; printf(" " #m); for (int i = 0; i < (int)sizeof v; i++) if (((unsigned char *)&v)[i]) printf(" %d:%x", i, ((unsigned char *)&v)[i]); memset(&v, 255, sizeof v); v.m = 0; for (int i = 0; i < (int)sizeof v; i++) if (((unsigned char *)&v)[i] != 255) printf(" %d:%x", i, ((unsigned char *)&v)[i]); v.m++; v.m += 1; v.m *= 1; printf(" = %lld\n", (long long)v.m); } while (0)
#define T(n) S(struct p##n); B(struct p##n,a); B(struct p##n,b); B(struct p##n,c); B(struct p##n,d); B(struct p##n,e); O(struct p##n,f); S(union q##n); S(union r##n); S(struct s##n); B(struct s##n,a); B(struct s##n,b); O(struct s##n,c); O(struct s##n,d); B(struct s##n,k); B(struct s##n,z); O(struct s##n,g); S(struct t##n); B(struct t##n,b); S(struct w##n); B(struct w##n,b)
int main(void) { T(0); 
S(struct v1); B(struct v1,a); B(struct v1,b); O(struct v1,c); B(struct v1,d); B(struct v1,e); S(struct v2); B(struct v2,a); B(struct v2,b); S(struct v3); O(struct v3,b); O(struct v3,in); O(struct v3,e); S(struct v4); O(struct v4,a); O(struct v4,b); O(struct v4,d); S(struct v5); O(struct v5,a); S(struct v6); O(struct v6,p); O(struct v6,q); S(struct v7); O(struct v7,arr); O(struct v7,d); O(struct v7,e); S(union v8); S(struct v9); B(struct v9,a); S(struct v10); B(struct v10,a); O(struct v10,d); S(struct v11); S(struct v12); O(struct v12,s);
return 0; }
