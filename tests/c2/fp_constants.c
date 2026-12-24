/* float and double constants on either side of every operator, zeros of both signs, across calls and in branches */
#include <math.h>
#include <stdio.h>

static float ff(float x) { return 1.5f - x * 2.5f + 3.25f / (x + .5f) - (x - .25f); }
static double fd(double x) { return 1.5 - x * 2.5 + 3.25 / (x + .5) - (x - .25); }
static double keep(double x) { double k = 0.1; x += k; x += sin(x) * k; x += cos(x) * k; return x * k + 0.1; }
static int cmp(float x) { return (x < .5f) | (x <= .5f) << 1 | (x > .5f) << 2 | (.5f > x) << 3 | (x == .5f) << 4 | (x != .5f) << 5 | (0 < x) << 6 | (x == 0) << 7; }
static int in(float x, float y, float z) { return x >= 0 && y >= 0 && z >= 0 && x < 20 && y < 20 && z < 20 ? 1 : (x < 0 || y < 0) || (z > 100 && !(x < 5)) ? 2 : 3; }

int main(void) {
    static float mem[4]; static double memd[4];
    for (int i = 0; i < 4; i++) { mem[i] = i & 1 ? -0.0f : 0.0f; memd[i] = i & 1 ? 0.3 : -0.0; }
    mem[2] = 7.5f; memd[2] += 2.25; memd[3] = 1 - memd[3];
    printf("%g %g %g %g | %g %g %g %g\n", mem[0], mem[1], mem[2], mem[3], memd[0], memd[1], memd[2], memd[3]);
    for (float x = -1.25f; x < 3; x += .75f) printf("%.6g %.12g %.12g %d\n", ff(x), fd(x), keep(x), cmp(x));
    printf("%d %d %d %d\n", cmp(.5f), cmp(NAN), cmp(-0.0f), cmp(INFINITY));
    float v[] = {-1, 0, 19.5f, 20, 101, NAN}; unsigned h = 0;
    for (int a = 0; a < 6; a++) for (int b = 0; b < 6; b++) for (int c = 0; c < 6; c++) h = h * 31 + in(v[a], v[b], v[c]);
    printf("%u\n", h);
    double z = 0.0, n = -0.0; float zf = 0, nf = -0.0f;
    printf("%d %d %d %d %d %d\n", signbit(z) != 0, signbit(n) != 0, signbit(z + n) != 0, signbit(n * 1) != 0, signbit(zf) != 0, signbit(nf - 0.0f) != 0);
    long double l = 0.5L; l = 1.25L - l * 3; printf("%.10Lg\n", l);
    unsigned u = 0x9e3779b1u; int s = 5; u = (u ^ 0x85ebca6bu) * 0x2c1b3c6du; s = s * -3 ^ 0x7fffffff; printf("%u %d\n", u, s);
    return 0;
}
