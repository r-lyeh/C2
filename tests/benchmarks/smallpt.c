/* smallpt, a path tracer by Kevin Beason, 2008 (kevinbeason.com/smallpt), in C: small structs passed and
   returned by value, everywhere.  Argument: samples per pixel.  Prints the picture's average color. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { double x, y, z; } Vec;
typedef struct { Vec o, d; } Ray;
enum { DIFF, SPEC, REFR };
typedef struct { double rad; Vec p, e, c; int refl; } Sphere;

static Vec vec(double x, double y, double z) { Vec v; v.x = x; v.y = y; v.z = z; return v; }
static Vec add(Vec a, Vec b) { return vec(a.x + b.x, a.y + b.y, a.z + b.z); }
static Vec sub(Vec a, Vec b) { return vec(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec mul(Vec a, double k) { return vec(a.x * k, a.y * k, a.z * k); }
static Vec mult(Vec a, Vec b) { return vec(a.x * b.x, a.y * b.y, a.z * b.z); }
static double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec cross(Vec a, Vec b) { return vec(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static Vec norm(Vec a) { return mul(a, 1 / sqrt(dot(a, a))); }
static Ray ray(Vec o, Vec d) { Ray r; r.o = o; r.d = d; return r; }

static const Sphere spheres[] = {
    {1e5,  { 1e5 + 1, 40.8, 81.6},   {0, 0, 0}, {.75, .25, .25}, DIFF},
    {1e5,  {-1e5 + 99, 40.8, 81.6},  {0, 0, 0}, {.25, .25, .75}, DIFF},
    {1e5,  {50, 40.8, 1e5},          {0, 0, 0}, {.75, .75, .75}, DIFF},
    {1e5,  {50, 40.8, -1e5 + 170},   {0, 0, 0}, {0, 0, 0},       DIFF},
    {1e5,  {50, 1e5, 81.6},          {0, 0, 0}, {.75, .75, .75}, DIFF},
    {1e5,  {50, -1e5 + 81.6, 81.6},  {0, 0, 0}, {.75, .75, .75}, DIFF},
    {16.5, {27, 16.5, 47},           {0, 0, 0}, {.999, .999, .999}, SPEC},
    {16.5, {73, 16.5, 78},           {0, 0, 0}, {.999, .999, .999}, REFR},
    {600,  {50, 681.6 - .27, 81.6},  {12, 12, 12}, {0, 0, 0},    DIFF},
};

static unsigned long long seed;
static double rnd(void) { seed = (seed * 0x5DEECE66DULL + 0xB) & 0xFFFFFFFFFFFFULL; return (double)(long long)seed * (1.0 / 281474976710656.0); }

static double intersect(const Sphere *s, const Ray *r) {
    Vec op = sub(s->p, r->o);
    double t, eps = 1e-4, b = dot(op, r->d), det = b * b - dot(op, op) + s->rad * s->rad;
    if (det < 0) return 0;
    det = sqrt(det);
    return (t = b - det) > eps ? t : (t = b + det) > eps ? t : 0;
}

static Vec radiance(Ray r, int depth) {
    double t = 1e20, d, p;
    int id = -1, i;
    for (i = sizeof spheres / sizeof spheres[0]; i--; )
        if ((d = intersect(&spheres[i], &r)) != 0 && d < t) t = d, id = i;
    if (id < 0) return vec(0, 0, 0);
    const Sphere *obj = &spheres[id];
    Vec x = add(r.o, mul(r.d, t)), n = norm(sub(x, obj->p)), nl = dot(n, r.d) < 0 ? n : mul(n, -1), f = obj->c;
    p = f.x > f.y && f.x > f.z ? f.x : f.y > f.z ? f.y : f.z;
    if (++depth > 5) {
        if (rnd() >= p || depth > 1000) return obj->e;
        f = mul(f, 1 / p);
    }
    if (obj->refl == DIFF) {
        double r1 = 2 * 3.14159265358979323846 * rnd(), r2 = rnd(), r2s = sqrt(r2);
        Vec w = nl, u = norm(cross(fabs(w.x) > .1 ? vec(0, 1, 0) : vec(1, 0, 0), w)), v = cross(w, u);
        Vec dir = norm(add(add(mul(u, cos(r1) * r2s), mul(v, sin(r1) * r2s)), mul(w, sqrt(1 - r2))));
        return add(obj->e, mult(f, radiance(ray(x, dir), depth)));
    }
    Ray refl = ray(x, sub(r.d, mul(n, 2 * dot(n, r.d))));
    if (obj->refl == SPEC) return add(obj->e, mult(f, radiance(refl, depth)));
    int into = dot(n, nl) > 0;
    double nc = 1, nt = 1.5, nnt = into ? nc / nt : nt / nc, ddn = dot(r.d, nl), cos2t = 1 - nnt * nnt * (1 - ddn * ddn);
    if (cos2t < 0) return add(obj->e, mult(f, radiance(refl, depth)));
    Vec tdir = norm(sub(mul(r.d, nnt), mul(n, (into ? 1 : -1) * (ddn * nnt + sqrt(cos2t)))));
    double a = nt - nc, b = nt + nc, R0 = a * a / (b * b), c = 1 - (into ? -ddn : dot(tdir, n));
    double Re = R0 + (1 - R0) * c * c * c * c * c, Tr = 1 - Re, P = .25 + .5 * Re;
    if (depth > 2) {
        if (rnd() < P) return add(obj->e, mult(f, mul(radiance(refl, depth), Re / P)));
        return add(obj->e, mult(f, mul(radiance(ray(x, tdir), depth), Tr / (1 - P))));
    }
    Vec back = mul(radiance(refl, depth), Re);
    return add(obj->e, mult(f, add(back, mul(radiance(ray(x, tdir), depth), Tr))));
}

int main(int argc, char *argv[]) {
    int w = 256, h = 192, samps = argc > 1 ? atoi(argv[1]) : 4, x, y, s;
    Vec cam = vec(50, 52, 295.6), dir = norm(vec(0, -0.042612, -1)), cx = vec(w * .5135 / h, 0, 0), cy = mul(norm(cross(cx, dir)), .5135);
    Vec sum = vec(0, 0, 0);
    for (y = 0; y < h; y++) {
        seed = (unsigned long long)(y + 1) * 1000003;
        for (x = 0; x < w; x++)
            for (s = 0; s < samps; s++) {
                double dx = rnd(), dy = rnd();         /* (in this order: a call's arguments have none) */
                Vec d = norm(add(add(mul(cx, (x + dx) / w - .5), mul(cy, (y + dy) / h - .5)), dir));
                sum = add(sum, radiance(ray(add(cam, mul(d, 140)), d), 0));
            }
    }
    sum = mul(sum, 1.0 / ((double)w * h * samps));
    printf("%.2f %.2f %.2f\n", sum.x, sum.y, sum.z);
    return 0;
}
