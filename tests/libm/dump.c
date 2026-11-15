/* make test: skipped (a tool: tests/libm/README.md) */
/* tests/libm/dump.c: runtime/libm.c2's functions on stdin's arguments ("sin 0x1p+1" a line), hex out;
   build: cc -O2 -fno-builtin -std=c2x -Dweak=maybe_unused -o dump dump.c -lm */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define NAMES X(exp) X(exp2) X(expm1) X(log) X(log2) X(log10) X(log1p) X(sin) X(cos) X(tan) X(atan) X(asin) X(acos) X(sinh) X(cosh) X(tanh) X(asinh) X(acosh) X(atanh) X(cbrt) X(erf) X(erfc) X(tgamma) X(lgamma)
#define X(n) static double my_##n(double);
NAMES
#undef X
static double my_pow(double, double); static double my_atan2(double, double); static double my_hypot(double, double);
#define exp my_exp
#define exp2 my_exp2
#define expm1 my_expm1
#define log my_log
#define log2 my_log2
#define log10 my_log10
#define log1p my_log1p
#define pow my_pow
#define sin my_sin
#define cos my_cos
#define tan my_tan
#define atan my_atan
#define atan2 my_atan2
#define asin my_asin
#define acos my_acos
#define sinh my_sinh
#define cosh my_cosh
#define tanh my_tanh
#define asinh my_asinh
#define acosh my_acosh
#define atanh my_atanh
#define cbrt my_cbrt
#define hypot my_hypot
#define erf my_erf
#define erfc my_erfc
#define tgamma my_tgamma
#define lgamma my_lgamma
#include "../../runtime/libm.c2"
int main(int argc, char **argv) {
    /* stdin: name x [y] per line (hex); stdout: result hex */
    char name[32]; char a[64], b[64];
    while (scanf("%31s %63s", name, a) == 2) {
        double x = strtod(a, 0), r;
        if (!strcmp(name, "pow") || !strcmp(name, "atan2") || !strcmp(name, "hypot")) {
            scanf("%63s", b); double y = strtod(b, 0);
            r = !strcmp(name, "pow") ? my_pow(x, y) : !strcmp(name, "atan2") ? my_atan2(x, y) : my_hypot(x, y);
        }
#define X(n) else if (!strcmp(name, #n)) r = my_##n(x);
        NAMES
#undef X
        else r = 0;
        printf("%a\n", r);
    }
    return 0;
}
