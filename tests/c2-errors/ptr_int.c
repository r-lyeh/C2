int f(int a) { return a != 0; }
int main(void) {
    int v = 1, *p = &v; char *z = 0, *y = (void *)0; long n = (long)p; _Bool b = p;      /* fine: 0, casts, _Bool */
    int k = p;
    p = n;
    return f(p) - 1 + (z != y) + (b - 1);
}
