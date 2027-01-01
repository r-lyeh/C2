/* a library's: debug_files.c leaves it out of -g */
static int lib_sum(const int *v, int n) { return n ? v[n - 1] + lib_sum(v, n - 1) * (n & 3) + lib_sum(v, n / 2) : 0; }
static int lib_each(const int *v, int n, int (*f)(const int *)) { int s = 0; for (int i = 0; i < n; i++) s += f(v); return s; }
