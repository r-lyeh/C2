// (const T[]){f(), v.member}: items of the element's struct type count one element each
#include <stdio.h>
typedef struct { int k, r; } Opnd;
static Opnd R(int r) { Opnd o = {1, r}; return o; }
typedef struct { int x; Opnd op; } Val;
static void f(const Opnd *o, int n) { int s = 0; for (int i = 0; i < n; i++) s += o[i].r; printf("%d:%d ", n, s); }
#define EMIT(...) f(((const Opnd[]){__VA_ARGS__}), (int)(sizeof((Opnd[]){__VA_ARGS__}) / sizeof(Opnd)))
int main(void) {
    Val sv = {0, {1, 5}};
    int sw = 3;
    EMIT(R(1));
    EMIT(R(sw), sv.op);
    EMIT(R(1), R(2), R(3));
    puts("");
    return 0;
}
