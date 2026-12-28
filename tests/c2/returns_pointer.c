/* A function that returns a function pointer or a pointer to an array, used before it's defined (sqlite's shell.c: apndDlSym): the compiler
   took it for one of the C library's, then met its body */
#include <stdio.h>
typedef int num;
struct vfs { void (*(*dlsym)(struct vfs *, void *, const char *))(void); };
static void (*look(struct vfs *v, void *p, const char *z))(void);
static struct vfs v = { look };
num (*pick(int k))(num);
int (*row(int k))[3];
num *const (*two(int a, int (*f)(int)))[2];
static void hi(void) { puts("hi"); }
int main(void) {
    v.dlsym(&v, 0, "hello")();
    printf("%d %d %d\n", look(&v, 0, "x") == 0, pick(1)(20), pick(0)(20));
    printf("%d %zu\n", (*row(1))[2], sizeof *row(0));
    printf("%d\n", *(*two(1, pick(1)))[0]);
    return 0;
}
static void (*look(struct vfs *v, void *p, const char *z))(void)
{
    return *z == 'h' ? hi : 0;
}
static num twice(num n) { return 2 * n; }
static num half(num n) { return n / 2; }
num (*pick(int k))(num) { return k ? twice : half; }
int (*row(int k))[3] { static int t[2][3] = {{1, 2, 3}, {4, 5, 6}}; return &t[k]; }
num *const (*two(int a, int (*f)(int)))[2] { static num n; static num *const p[2] = {&n, &n}; n = f(a) + 5; return &p; }
