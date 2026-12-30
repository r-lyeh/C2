// _Alignas(N) and __attribute__((aligned(N))) on variables, over 16 bytes: globals, statics, locals, in a recursion
#include <stdio.h>
#include <stdint.h>
static char pad0 = 1; _Alignas(64) char g64[3] = {1}; char pad1 = 2; _Alignas(32) static float g32[8]; static char pad2; _Alignas(256) int g256;
struct S { char a; _Alignas(32) int v; }; struct S gs; 
int f(int n) { char c = n; _Alignas(64) char l64[5]; char d; _Alignas(32) float l32[8]; struct S ls; static _Alignas(128) char s128[3]; l64[0] = c; l32[0] = 1; ls.v = 1; d = c;
  printf("local %d %d %d static %d\n", (int)((uintptr_t)l64 % 64), (int)((uintptr_t)l32 % 32), (int)((uintptr_t)&ls % 32), (int)((uintptr_t)s128 % 128)); return n ? f(n - 1) + d : (int)l32[0]; }
int main(void) { printf("global %d %d %d %d\n", (int)((uintptr_t)g64 % 64), (int)((uintptr_t)g32 % 32), (int)((uintptr_t)&g256 % 256), (int)((uintptr_t)&gs % 32)); f(3); return 0; }
