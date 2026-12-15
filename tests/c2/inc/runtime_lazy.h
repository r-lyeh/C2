// tests/c2/runtime_lazy.c2's header: map, named here only (read after the runtime: compiled again with it)
static int counted(void) { map(int, int) m = {}; m[1] = 10; m[2] = 20; int n = m.count(); m.free(); return n; }
