/* Hot reload test, host side: a C program that embeds C² and recompiles scripts while it runs, as a
   game does.  Checks the contract in c2.h: what a reload replaces, what a failed compile keeps,
   [[persist]] globals, __on_reload(), C2_keep_previous, and many reload cycles.  Every scenario runs
   with the machine-code generator, the interpreter and lazy generation.  test.py builds and runs
   it (suite "c2-reload"); by hand:
       cl /O1 /DNDEBUG /MT tests\c2-reload\reload.c 3rd\mir.c 3rd\mir-gen.c && reload
       cc -O1 -DNDEBUG tests/c2-reload/reload.c 3rd/mir.c 3rd/mir-gen.c -lm -ldl -lpthread -o reload && ./reload
   Exit code 0 when every check passes. */
#define C2_IMPLEMENTATION
#include "../../c2.h"          /* C² itself, as a library */
#include <signal.h>
#ifdef _WIN32
#include <process.h>                    /* (threads: _beginthreadex; not <windows.h>, whose TokenType is c2.h's) */
__declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *h, unsigned long ms);
__declspec(dllimport) int __stdcall CloseHandle(void *h);
#else
#include <pthread.h>
#endif

static int failures, checks;
static const char *mode_name;
static volatile int last_line;                  /* the last compile or check reached: where a crash happened */
#define CHECK(ok, ...) do { last_line = __LINE__; checks++; if (!(ok)) { failures++; printf("  [%s] line %d: ", mode_name, __LINE__); \
    printf(__VA_ARGS__); printf("\n"); } } while (0)

static void on_crash(int sig) {
    printf("reload: crashed (signal %d) in [%s] after reload.c line %d\n", sig, mode_name, last_line);
    fflush(stdout);
    _Exit(3);
}

static C2 *c2;
#define compile(src) (last_line = __LINE__, compile_(src))
static int compile_(const char *src) {         /* 1 on success; prints unexpected errors */
    const char *err = C2_compile(c2, "script.c2", src);
    if (*err) printf("  [%s] compile error: %s", mode_name, err);
    return !*err;
}
#define FN(T, name) ((T)C2_get(c2, name))
#define VAR(T, name) (*(T *)C2_get(c2, name))

static void basics(void) {
    /* a reload replaces functions and re-runs initializers of plain globals */
    compile("int version(void) { return 1; }  int plain = 1;  void touch(void) { plain = 9; }");
    CHECK(FN(int (*)(void), "version")() == 1, "version 1");
    FN(void (*)(void), "touch")();
    CHECK(VAR(int, "plain") == 9, "plain set to 9");
    compile("int version(void) { return 2; }  int plain = 1;");
    CHECK(FN(int (*)(void), "version")() == 2, "version 2 after the reload");
    CHECK(VAR(int, "plain") == 1, "a plain global starts again (got %d)", VAR(int, "plain"));
    CHECK(C2_get(c2, "touch") == NULL, "touch() is gone");

    /* a failed compile keeps the loaded program, function pointers included */
    int (*v)(void) = FN(int (*)(void), "version");
    const char *err = C2_compile(c2, "script.c2", "int version(void) { return 3 }");
    CHECK(*err != '\0', "the broken script fails");
    CHECK(v() == 2 && FN(int (*)(void), "version") == v, "the old program is still there");
}

static void persist(void) {
    /* kept: same name and type, whatever the new initializer says */
    compile("[[persist]] int score = 5;  void add(int n) { score += n; }");
    FN(void (*)(int), "add")(10);
    compile("[[persist]] int score = 0;  int get(void) { return score; }");
    CHECK(FN(int (*)(void), "get")() == 15, "score kept (got %d)", FN(int (*)(void), "get")());

    /* without the runtime (no reflection tables to move it by), a changed type starts again from its
       initializer, with a warning; with it, migrate() below */
    C2_runtime(c2, 0);
    compile("[[persist]] double score = 1.5;");
    CHECK(VAR(double, "score") == 1.5, "score re-initialized as a double");
    CHECK(strstr(C2_errors(c2), "type changed from 'int' to 'double'") != NULL, "warning: %s", C2_errors(c2));
    C2_runtime(c2, 1);

    /* removed, then back: the program in between didn't have it, so it starts again */
    compile("int other;");
    compile("[[persist]] double score = 2.5;");
    CHECK(VAR(double, "score") == 2.5, "score back with its initializer");

    /* only [[persist]] globals carry over, and a global can become persistent at a reload */
    compile("int hp = 10;  void hit(void) { hp -= 3; }");
    FN(void (*)(void), "hit")();
    compile("[[persist]] int hp = 10;");
    CHECK(VAR(int, "hp") == 7, "hp carried over once marked (got %d)", VAR(int, "hp"));

    /* structs, arrays, heap pointers (the heap belongs to the process, not the program) */
    compile("struct P { int x, y; };  [[persist]] struct P pos;  [[persist]] int grid[4];\n"
            "[[persist]] char *name;\n"
            "void init(void) { pos.x = 3; pos.y = 4; grid[3] = 42; name = strdup(\"hero\"); }");
    FN(void (*)(void), "init")();
    compile("struct P { int x, y; };  [[persist]] struct P pos;  [[persist]] int grid[4];\n"
            "[[persist]] char *name;\n"
            "int sum(void) { return pos.x + pos.y + grid[3] + (int)strlen(name); }  void done(void) { free(name); }");
    CHECK(FN(int (*)(void), "sum")() == 3 + 4 + 42 + 4, "struct, array and heap string kept");
    FN(void (*)(void), "done")();

    /* a persisted function pointer moves to the new program's function of the same name */
    compile("int f1(void) { return 1; }  [[persist]] int (*op)(void);  void pick(void) { op = f1; }");
    FN(void (*)(void), "pick")();
    compile("int f1(void) { return 100; }  [[persist]] int (*op)(void);  int call(void) { return op(); }");
    CHECK(FN(int (*)(void), "call")() == 100, "op() calls the new f1");
    compile("int f2(void) { return 2; }  [[persist]] int (*op)(void);  int is_null(void) { return op == NULL; }");
    CHECK(FN(int (*)(void), "is_null")(), "op is NULL when f1 is gone");
    CHECK(strstr(C2_errors(c2), "pointed to 'f1'") != NULL, "warning: %s", C2_errors(c2));
}

static void closures(void) {
    /* a persisted closure moves to the new program's code when its text and its captures are the same */
#define PRE "closure(int(int)) mk(int k, string s) { return [k, s](int x) { return x * k + (int)s.len(); }; }\nint half(int x) { return x / " 
#define G "[[persist]] closure(int(int)) f;  [[persist]] array(closure(int(int))) all;  struct B { string n; closure(int(int)) act; int (*fp)(int); };  [[persist]] B b;  [[persist]] map(string, closure(int(int))) m;\n" \
          "[[persist]] closure(int(int)) nested, plain, gone;\n"
#define CALLS "int c1(void) { return f(2); }  int c2(void) { int t = 0; for (auto g : all) t += g(10); return t; }  int c3(void) { return b.act(5) + b.fp(8); }\n" \
              "int c4(void) { return m[\"a\"](3); }  int c5(void) { return nested(1); }  int c6(void) { return plain(100); }  int c7(void) { return gone == NULL; }\n"
    compile(PRE "2; }\n" G CALLS "void set(void) { f = mk(3, \"a text long enough to be on the heap, I think\"); all.push(f); all.push(half); all.push([](int x) { return x + 1; }); b = {\"b\", mk(4, \"\"), half};\n"
            "  m[\"a\"] = mk(5, \"z\"); nested = [g = mk(6, \"\"), h = half](int x) { return g(x) + h(20); }; plain = half; int q = 1; gone = [q](int x) { return q; }; }");
    FN(void (*)(void), "set")();
    CHECK(FN(int (*)(void), "c1")() == 51 && FN(int (*)(void), "c2")() == 75 + 5 + 11 && FN(int (*)(void), "c3")() == 24, "closures, before");
    CHECK(FN(int (*)(void), "c4")() == 16 && FN(int (*)(void), "c5")() == 16 && FN(int (*)(void), "c6")() == 50 && !FN(int (*)(void), "c7")(), "closures, before (2)");
    for (int i = 0; i < 3; i++) {
        compile("int pad(int x) { return [x](int y) { return x + y; }(1); }\n" PRE "4; }\n" G CALLS "void same(void) { all.push([](int x) { return x + 1; }); int q = 1; auto n = [g = mk(6, \"\"), h = half](int x) { return g(x) + h(20); }; }");
        CHECK(FN(int (*)(void), "c1")() == 51, "f: %d", FN(int (*)(void), "c1")());
        CHECK(FN(int (*)(void), "c2")() == 75 + 2 + 11, "an array of them: %d", FN(int (*)(void), "c2")());
        CHECK(FN(int (*)(void), "c3")() == 22, "a struct's: %d", FN(int (*)(void), "c3")());
        CHECK(FN(int (*)(void), "c4")() == 16, "a map's: %d", FN(int (*)(void), "c4")());
        CHECK(FN(int (*)(void), "c5")() == 11, "one that captured another: %d", FN(int (*)(void), "c5")());
        CHECK(FN(int (*)(void), "c6")() == 25, "a plain function's, the new half: %d", FN(int (*)(void), "c6")());
        CHECK(FN(int (*)(void), "c7")(), "one the new program doesn't have is empty");
        if (!i) CHECK(strstr(C2_errors(c2), "'gone' held a closure that the new program doesn't have") != NULL, "warning: %s", C2_errors(c2));
    }
    compile("struct B { string n; closure(int(int)) act; int (*fp)(int); int more = 7; };  [[persist]] B b;  int nact(void) { return b.act == NULL; }");
    CHECK(FN(int (*)(void), "nact")() && strstr(C2_errors(c2), "'b.act' held a closure") != NULL, "moved field by field: %s", C2_errors(c2));
}

static void on_reload(void) {
    /* __on_reload runs after the persisted values are in, and not on the first compile */
    const char *src = "[[persist]] int reloads;  int seen_score;  [[persist]] int score = 1;\n"
                      "void __on_reload(void) { reloads++; seen_score = score; }";
    C2_delete(c2);
    c2 = C2_new();
    if (strcmp(mode_name, "interp") == 0) C2_use_interpreter(c2, 1);
    if (strcmp(mode_name, "lazy") == 0) C2_set_lazy(c2, 1);
    compile(src);
    CHECK(VAR(int, "reloads") == 0, "not called on the first compile");
    VAR(int, "score") = 77;
    compile(src);
    CHECK(VAR(int, "reloads") == 1, "called once");
    CHECK(VAR(int, "seen_score") == 77, "after the values were carried (saw %d)", VAR(int, "seen_score"));
    compile(src);
    CHECK(VAR(int, "reloads") == 2, "called again");
}

static void keep_previous(void) {
    compile("const char *name(void) { return \"alpha\"; }  int level = 7;");
    const char *s = FN(const char *(*)(void), "name")();
    C2_keep_previous(c2, 1);
    compile("const char *name(void) { return \"beta\"; }");
    CHECK(strcmp(s, "alpha") == 0, "a string literal of the old program stays valid");
    CHECK(C2_get_previous(c2, "level") && *(int *)C2_get_previous(c2, "level") == 7, "old global readable");
    CHECK(strcmp(FN(const char *(*)(void), "name")(), "beta") == 0, "the new program is loaded");
    const char *(*old)(void) = (const char *(*)(void))C2_get_previous(c2, "name");
    CHECK(old && strcmp(old(), "alpha") == 0, "the old function still runs");
    compile("const char *name(void) { return \"gamma\"; }");   /* the next reload replaces the previous one */
    CHECK(strcmp(((const char *(*)(void))C2_get_previous(c2, "name"))(), "beta") == 0, "previous is now beta");
    C2_release_previous(c2);
    CHECK(C2_get_previous(c2, "name") == NULL, "released");
    C2_release_previous(c2);                                   /* twice: nothing to do */
    C2_keep_previous(c2, 0);
}

static void coroutines(void) {
    /* a suspended coroutine's stack returns into the program: reloading then is refused */
    const char *src = "#import \"runtime/coro\"\n"
                      "int n;  co *c;\n"
                      "void tick(void *arg) { for (;;) { n++; co_yield(); } }\n"
                      "void start(void) { c = co_create(tick); c.resume(); }\n"
                      "void stop(void) { c.free(); }\n";
    compile(src);
    FN(void (*)(void), "start")();
    CHECK(VAR(int, "n") == 1, "the coroutine ran once");
    const char *err = C2_compile(c2, "script.c2", src);
    CHECK(strstr(err, "can't reload while 1 coroutine is suspended") != NULL, "reload refused: %s", err);
    CHECK(VAR(int, "n") == 1 && FN(void (*)(void), "stop") != NULL, "the old program is still loaded");
    FN(void (*)(void), "stop")();
    CHECK(compile(src), "reload works once it is freed");
}

static void many(void) {
    /* many cycles: state carried every time, nothing piles up (run it under Valgrind or ASan) */
    const char *a = "[[persist]] long count;  void __on_reload(void) { count++; }  int which(void) { return 1; }";
    const char *b = "[[persist]] long count;  void __on_reload(void) { count++; }  int which(void) { return 2; }";
    int n = 100, ok = 1;                              /* (each compile has the runtime: ~0.2 s) */
    compile(a);
    VAR(long, "count") = 0;
    for (int i = 1; i <= n && ok; i++) {
        ok = compile(i % 2 ? b : a);
        ok = ok && FN(int (*)(void), "which")() == (i % 2 ? 2 : 1) && VAR(long, "count") == i;
    }
    CHECK(ok, "%d reloads in a row", n);
}

static void reflected(void) {
    /* C2_reflected: a host finds a script's global by name (a console, an editor); after a reload, in the new one */
    const char *v1 = "#import \"runtime/reflect\"\n"
                     "enum Class { WARRIOR, MAGE };  struct Vec { float x, y; };\n"
                     "struct Hero { int hp; Vec pos; array(int) bag; Class cls; unsigned lvl : 4; Hero *target; };\n"
                     "Hero hero = {75, {3, 4}};  Hero boss = {.hp = 900};  [[skip]] int hidden;\n"
                     "void setup(void) { array_push(hero.bag, 10); array_push(hero.bag, 20); hero.cls = MAGE; hero.lvl = 9; hero.target = &boss; }\n";
    const char *v2 = "#import \"runtime/reflect\"\n"
                     "struct Hero { char name[8]; [[clamp(0, 50)]] double hp; };  Hero hero = {\"Bo\", 12.5};\n";
    CHECK(compile(v1), "the first script");
    FN(void (*)(void), "setup")();
    c2ref r = C2_reflected(c2, "hero.hp");
    CHECK(r.type && r.type->kind == C2_INT && *(int *)r.p == 75 && r.field && !strcmp(r.field->name, "hp"), "hero.hp");
    *(int *)r.p = 80;
    CHECK(VAR(int, "hero") == 80, "set through the reference");
    r = C2_reflected(c2, "/hero/pos/y");
    CHECK(r.type && !strcmp(r.type->name, "float") && *(float *)r.p == 4, "/hero/pos/y");
    r = C2_reflected(c2, "hero.bag[1]");
    CHECK(r.type && *(int *)r.p == 20, "hero.bag[1]");
    CHECK(!C2_reflected(c2, "hero.bag[2]").type && !C2_reflected(c2, "hero.nope").type && !C2_reflected(c2, "hidden").type, "not found");
    r = C2_reflected(c2, "hero.cls");
    CHECK(r.type && r.type->kind == C2_ENUM && r.type->count == 2 && !strcmp(r.type->values[*(int *)r.p].name, "MAGE"), "an enum, by its table");
    r = C2_reflected(c2, "hero.lvl");
    CHECK(r.bits == 4 && ((*(unsigned *)r.p >> r.bitpos) & 15) == 9, "a bit-field");
    r = C2_reflected(c2, "hero.target.hp");
    CHECK(r.type && *(int *)r.p == 900, "through a pointer");
    CHECK(compile(v2), "the second script");
    r = C2_reflected(c2, "hero.hp");
    CHECK(r.type && r.type->kind == C2_FLOAT && *(double *)r.p == 12.5 && (r.field->flags & C2_CLAMP) && r.field->max == 50, "the new hero.hp");
    r = C2_reflected(c2, "hero.name");
    CHECK(r.type && r.type->kind == C2_ARRAY && !strcmp((char *)r.p, "Bo") && !strcmp(r.type->name, "char [8]"), "hero.name");
    CHECK(!C2_reflected(c2, "boss").type, "boss is gone");
    C2_runtime(c2, 0);
    CHECK(compile("int plain = 1;") && !C2_reflected(c2, "plain").type, "no runtime: no list");
    C2_runtime(c2, 1);
    CHECK(compile("int plain = 1;") && C2_reflected(c2, "plain").type, "the runtime comes without asking: a list");
}

static const char *inner_error;
static int host_recompile(void) {               /* the script calls this; it compiles, as a console would */
    const char *e = C2_compile(c2, "script.c2", "int value(void) { return 2; }");
    inner_error = e;
    return *e != 0;
}
/* C2_guard: a crash in guarded script calls comes back as an error; the program is set aside until a
   compile succeeds; the host's own signal handlers stay theirs */
static int guard_which;
static void guarded(void *ud) {
    int *out = (int *)ud;
    if (guard_which == 0) *out = FN(int (*)(int), "safe")(20);
    if (guard_which == 1) *out = FN(int (*)(int *), "deref")(NULL);
    if (guard_which == 2) *out = FN(int (*)(int), "divide")(0);
    if (guard_which == 3) FN(void (*)(void), "fail")();
    if (guard_which == 4) *out = FN(int (*)(int), "deep")(1);
}
static const char *guard_run(int which, int *out) {
    printf("reload:   guard %d\n", which), fflush(stdout);   /* (a crash it doesn't contain: which one) */
    guard_which = which; *out = 0; return C2_guard(c2, guarded, out);
}
static void guard(void) {
    const char *src =
        "int safe(int x) { return x + 1; }\n"
        "int deref(int *p) { return *p; }\n"
        "int divide(int x) { return 10 / x; }\n"
        "void fail(void) { abort(); }\n"
        "int deep(int n) { volatile int pad[64]; pad[0] = n; return deep(n + 1) / 2 + pad[0]; }\n";   /* (deep(n + 1) + x: a loop now) */
    int out;
    CHECK(compile(src) && !*guard_run(0, &out) && out == 21 && !C2_faulted(c2), "a guarded call that returns");
    const char *r = guard_run(1, &out);
    CHECK(strstr(r, "SIGSEGV") && C2_faulted(c2), "a NULL read came back (%s)", r);
    CHECK(*guard_run(0, &out) && out == 0, "set aside: no more calls");
    CHECK(compile(src) && !C2_faulted(c2) && !*guard_run(0, &out) && out == 21, "a compile brings it back");
    r = guard_run(2, &out);
    CHECK(strstr(r, "SIGFPE"), "a division by zero came back (%s)", r);
    CHECK(compile(src) && strstr(guard_run(3, &out), "SIGABRT"), "abort() came back");
    if (strcmp(mode_name, "interp")) {                 /* (the interpreter: slow to overflow) */
        CHECK(compile(src) && *guard_run(4, &out) && C2_faulted(c2), "a stack overflow came back");
    }
    CHECK(compile(src) && !*guard_run(0, &out) && out == 21, "and runs again");
    void (*h)(int) = signal(SIGSEGV, on_crash);
    CHECK(h == on_crash, "the host's own SIGSEGV handler is back");
}

/* C2_set_arena: the programs' memory from the instance's arena, capped; kept across reloads; frozen
   after a crash in C2_guard */
static void arena(void) {
    C2 *saved = c2;
    c2 = C2_new();
    if (!strcmp(mode_name, "interp")) C2_use_interpreter(c2, 1);
    CHECK(C2_set_arena(c2, 1, 1 << 20), "an arena");
    const char *src =
        "[[persist]] char *kept;\n"
        "char *keep(const char *s) { kept = strdup(s); return kept; }\n"
        "int grow(int n) { int *p = 0; for (int i = 0; i < n; i++) { p = realloc(p, (i + 1) * sizeof *p); if (!p) return -1; p[i] = i; } int s = 0; for (int i = 0; i < n; i++) s += p[i]; free(p); return s; }\n"
        "int hog(void) { int n = 0; while (n < 100000 && malloc(4096)) n++; return n; }\n"
        "void smash(void) { char *p = malloc(16); memset(p, 0, 100000000); }\n"
        "int strings(void) { string s = \"a string long enough to be on the heap, twice over\"; s += s; int n = (int)s.len(); s.free(); return n; }\n";
    CHECK(compile(src), "compiles with an arena");
    CHECK(!strcmp(FN(char *(*)(const char *), "keep")("hero"), "hero") && C2_arena_used(c2) > 0, "strdup from the arena (%zu bytes)", C2_arena_used(c2));
    CHECK(FN(int (*)(int), "grow")(1000) == 499500, "realloc grows in it");
    CHECK(FN(int (*)(void), "strings")() == 100, "the runtime's strings use it");
    CHECK(compile(src) && !strcmp(VAR(char *, "kept"), "hero"), "a [[persist]] pointer into it survives a reload");
    int n = FN(int (*)(void), "hog")();
    CHECK(n > 100 && n < 300 && C2_arena_used(c2) <= (1 << 20), "the cap: malloc returns NULL past 1 MiB (%d blocks)", n);
    size_t used, peak, mapped, frozen;
    C2_arena_stats(c2, &used, &peak, &mapped, &frozen);
    CHECK(used == C2_arena_used(c2) && peak >= used && mapped >= peak && frozen == 0,
          "C2_arena_stats: used %zu, peak %zu, mapped %zu, frozen %zu", used, peak, mapped, frozen);
    int out;
    CHECK(compile("[[persist]] char *kept; int deref(int *p) { return *p; } char *again(void) { return strdup(\"new\"); }"), "recompiled");
    guard_which = 1;
    const char *r = C2_guard(c2, guarded, &out);
    CHECK(*r && C2_arena_used(c2) == 0, "a crash froze the arena (%zu bytes in use)", C2_arena_used(c2));
    CHECK(!strcmp(VAR(char *, "kept"), "hero"), "what it held is still readable");
    C2_arena_stats(c2, &used, &peak, &mapped, &frozen);
    CHECK(frozen > 0 && frozen <= mapped && peak > 0, "the frozen part: %zu of %zu bytes mapped", frozen, mapped);
    CHECK(compile("[[persist]] char *kept; char *again(void) { return strdup(\"new\"); }") &&
          !strcmp(FN(char *(*)(void), "again")(), "new") && C2_arena_used(c2) > 0, "new memory from new chunks");
    C2_delete(c2);
    c2 = saved;
}

/* any number of instances with an arena at once (it was 8), each program's memory from its own:
   instance i holds i + 1 blocks, so each arena's use differs from the others' */
/* C2_set_allocator: the host's own allocator at the bottom of its programs' stack */
static size_t host_calls, host_live;
static void *host_alloc(void *p, size_t size, size_t opts) {
    host_calls++;
    if (!size) { host_live--; free(p); return NULL; }
    size_t al = opts & ~((size_t)0xFF << 56);
    void *r = NULL;
    if (al < 16) al = 16;
#ifdef _WIN32
    r = malloc(size);                                  /* (16-aligned on x64: all this test asks for) */
#else
    if (posix_memalign(&r, al, size)) r = NULL;
#endif
    if (r) host_live++;
    return r;
}
static void host_allocator(void) {
    C2 *saved = c2;
    c2 = C2_new();
    if (!strcmp(mode_name, "interp")) C2_use_interpreter(c2, 1);
    C2_set_allocator(c2, host_alloc);
    const char *src =
        "char *keep(const char *s) { return strdup(s); }\n"
        "int grow(int n) { array(int) a; for (int i = 0; i < n; i++) a.push(i); int s = 0; for (int x : a) s += x; return s; }\n"
        "void drop(char *p) { free(p); }\n";
    CHECK(compile(src), "compiles with the host's allocator");
    host_calls = host_live = 0;
    char *k = FN(char *(*)(const char *), "keep")("hero");
    CHECK(k && !strcmp(k, "hero") && host_calls >= 1 && host_live == 1, "strdup through it (%zu calls)", host_calls);   /* (a block at a page's start is skipped: more calls) */
    CHECK(FN(int (*)(int), "grow")(1000) == 499500 && host_live == 1, "an array grows and goes back in it (%zu calls)", host_calls);
    FN(void (*)(char *), "drop")(k);
    CHECK(host_live == 0, "the program's free() finds it");
    C2_set_allocator(c2, NULL);
    CHECK(compile(src), "and without it again");
    host_calls = 0;
    k = FN(char *(*)(const char *), "keep")("x");
    CHECK(k && host_calls == 0, "the C library's");
    free(k);
    C2_delete(c2);
    c2 = saved;
}

static void many_arenas(void) {
    enum { N = 20 };
    C2 *all[N];
    int ok = 1;
    for (int i = 0; i < N; i++) {
        all[i] = C2_new();
        if (!strcmp(mode_name, "interp")) C2_use_interpreter(all[i], 1);
        ok &= C2_set_arena(all[i], 1, 0);
        char src[200];
        snprintf(src, sizeof src, "#include <stdlib.h>\nint take(void) { int n = 0; for (int k = 0; k < %d; k++) n += malloc(100) != 0; return n; }", i + 1);
        ok &= !*C2_compile(all[i], "arena.c", src);
    }
    CHECK(ok, "%d instances with an arena, each compiled", N);
    for (int i = 0; i < N; i++) {
        int (*take)(void) = (int (*)(void))C2_get(all[i], "take");
        ok &= take && take() == i + 1;
    }
    size_t one = 0;
    for (int i = 0; i < N; i++) {
        size_t used;
        C2_arena_stats(all[i], &used, NULL, NULL, NULL);
        if (i == 0) one = used;
        ok &= one > 0 && used == one * (size_t)(i + 1);   /* its own blocks, none of another's */
    }
    CHECK(ok, "each program's malloc from its own instance's arena (%zu bytes a block)", one);
    for (int i = 0; i < N; i++) C2_delete(all[i]);
}

/* C2_functions (a host calling a .c program's functions by name), C2_diagnostics (errors as records),
   C2_set_hook / C2_breakpoint / C2_frame / C2_local (a debugger) */
static int hook_breaks, hook_calls, hook_hp;
static int host_peek(void) {                           /* called by the script: its caller's locals, read and written */
    C2Local l;
    C2FrameInfo fr;
    int seen = -1;
    if (C2_frame(0, &fr))
        for (int i = 0; i < fr.nlocals; i++)
            if (C2_local(0, i, &l) && !strcmp(l.name, "gold")) seen = *(int *)l.at, *(int *)l.at += 1000;
    return seen;
}
static void dbg_hook(int ev, void *ud) {
    (void)ud;
    C2FrameInfo fr;
    if (!C2_frame(0, &fr)) return;
    if (ev == C2_HOOK_CALL) hook_calls++;
    if (ev != C2_HOOK_BREAK) return;
    hook_breaks++;
    C2Local l;
    for (int i = 0; i < fr.nlocals; i++)
        if (C2_local(0, i, &l) && !strcmp(l.name, "hp")) {
            hook_hp = *(int *)l.at;
            if (hook_breaks == 1) C2_local_set(0, i, "120");
        }
}
static void host_api(void) {
    C2 *saved = c2;
    c2 = C2_new();
    if (!strcmp(mode_name, "interp")) C2_use_interpreter(c2, 1);
    if (!strcmp(mode_name, "lazy")) C2_set_lazy(c2, 1);
    C2_list_functions(c2, 1);
    CHECK(compile_("typedef struct { float x, y; } V2;\n"
                   "int add(int a, int b) { return a + b; }\n"
                   "V2 v2add(V2 a, V2 b) { V2 r = {a.x + b.x, a.y + b.y}; return r; }\n"
                   "int sum(int n, ...) { return n; }\n") || 1, "");
    int n = 0;
    const C2Function *f = C2_functions(c2, &n);
    int a = 2, b = 40, r = 0;
    void *args[2] = {&a, &b};
    struct { float x, y; } p = {1, 2}, q = {10, 20}, s = {0, 0};
    void *va[2] = {&p, &q};
    for (int i = 0; i < n; i++) {
        if (!strcmp(f[i].name, "add")) f[i].call(args, &r);
        if (!strcmp(f[i].name, "v2add")) f[i].call(va, &s);
    }
    CHECK(n == 2 && r == 42 && s.x == 11 && s.y == 22, "C2_functions: %d functions, add %d, v2add %g %g", n, r, s.x, s.y);
    CHECK(f && !strcmp(f[1].signature, "V2 v2add(V2 a, V2 b)"), "a signature (%s)", f ? f[1].signature : "-");
    static const char *sigs[][2] = {{"add", "int add(int a, int b)"}, {"v2add", "V2 v2add(V2 a, V2 b)"}, {"sum", "int sum(int n, ...)"},
        {"cmp", "int cmp(int (*f)(int, const char *s), int (*rows)[4])"}, {"nope", NULL}};
    CHECK(!C2_signature(c2, "nope"), "C2_signature: none");
    CHECK(compile_("typedef struct { float x, y; } V2;\nint add(int a, int b) { return a + b; }\nV2 v2add(V2 a, V2 b) { return a; }\n"
                   "int sum(int n, ...) { return n; }\nint cmp(int (*f)(int, const char *s), int rows[3][4]) { return 0; }\n") || 1, "");
    for (int i = 0; i < 5; i++) {
        const char *g = C2_signature(c2, sigs[i][0]);
        CHECK(g ? sigs[i][1] && !strcmp(g, sigs[i][1]) : !sigs[i][1], "C2_signature(%s): %s", sigs[i][0], g ? g : "NULL");
    }
    CHECK(!*C2_compile(c2, "sig.c2", "struct Hero { string name; int hp; };\nvoid Hero_hit(Hero *h, int damage = 10) { h.hp -= damage; }\n"
                       "int show(int x) { return x; }\nint show(string s) { return 1; }\narray(string) names(array(int) xs) { return {}; }\n"), "sig.c2");
    static const char *more[][2] = {{"sqrt", "double sqrt(double x)"}, {"Hero_hit", "void Hero_hit(Hero *h, int damage = 10)"},
        {"show", "int show(int x)\nint show(string s)"}, {"names", "array(string) names(array(int) xs)"}, {"add", NULL}};
    for (int i = 0; i < 5; i++) {
        const char *g = C2_signature(c2, more[i][0]);
        CHECK(g ? more[i][1] && !strcmp(g, more[i][1]) : !more[i][1], "C2_signature(%s): %s", more[i][0], g ? g : "NULL");
    }
    C2_compile(c2, "game.c2", "int main() {\n    int y = undefined_name + 1;\n    return y;\n}\n");
    const C2Diagnostic *d = C2_diagnostics(c2, &n);
    CHECK(n == 1 && d[0].severity == 2 && d[0].line == 2 && d[0].column == 13 && !strcmp(d[0].file, "game.c2") &&
          strstr(d[0].message, "undefined_name"), "C2_diagnostics: %d, %s:%d:%d %s", n, n ? d[0].file : "", n ? d[0].line : 0, n ? d[0].column : 0, n ? d[0].message : "");
    C2_set_debug(c2, 1);
    C2_add_symbol(c2, "host_peek", (void *)host_peek);
    CHECK(compile_("int host_peek(void);\n"
                   "int shop(int gold, short tax, double rate) {\n"
                   "    int seen = 0;\n"
                   "    for (int i = 0; i < 3; i++) { gold -= tax; rate *= 2; seen += host_peek(); }\n"
                   "    return gold * 10 + (seen == 90 + 1080 + 2070) + (int)rate;\n"
                   "}\n") && FN(int (*)(int, short, double), "shop")(100, 10, 0.25) == 3070 * 10 + 1 + 2,
          "a local kept in a register under -g: a host sees it, and its change is seen");
    CHECK(compile_("double mix(double a, int b, float c, double d, double e, float f) { return a + b * 10 + c * 100 + d * 1000 + e * 10000 + f * 100000; }\n") &&
          FN(double (*)(double, int, float, double, double, float), "mix")(1, 2, 3, 4, 5, 6) == 654321, "a host's doubles and floats, between integers");
    CHECK(compile_("int damage(int hp, int hit) {\n"
                   "    return hp - hit;\n"
                   "}\n"
                   "int fight(void) {\n"
                   "    int hp = 100;\n"
                   "    for (int round = 0; round < 3; round++) {\n"
                   "        hp = damage(hp, 10);\n"
                   "    }\n"
                   "    return hp;\n"
                   "}\n"), "a program to debug");
    C2_breakpoint("script.c2", 7, 1);
    C2_set_hook(dbg_hook, C2_HOOK_BREAK | C2_HOOK_CALL, NULL);
    hook_breaks = hook_calls = 0;
    int hp = FN(int (*)(void), "fight")();
    C2_set_hook(NULL, 0, NULL);
    C2_breakpoint("script.c2", 7, 0);
    CHECK(hook_breaks == 3 && hook_calls == 4 && hook_hp == 100 && hp == 90,
          "breakpoints %d, calls %d, hp seen %d, hp set to 120 then 3 hits: %d", hook_breaks, hook_calls, hook_hp, hp);
    CHECK(FN(int (*)(void), "fight")() == 70 && hook_breaks == 3, "no hook: runs as before");
    C2_breakpoint("script.c2", 7, 1);                  /* (lines 7 and 4103 share a bit of the host's line map; */
    C2_breakpoint("script.c2", 4103, 1);               /* another file's 7 isn't this one's) */
    C2_breakpoint("other.c2", 9, 1);
    C2_breakpoint("script.c2", 4103, 0);
    C2_set_hook(dbg_hook, C2_HOOK_BREAK, NULL);
    hook_breaks = 10;                                  /* (past the first: hp is left alone) */
    FN(int (*)(void), "fight")();
    int kept = hook_breaks - 10;
    C2_breakpoint("script.c2", 7, 0);
    FN(int (*)(void), "fight")();
    C2_set_hook(NULL, 0, NULL);
    C2_breakpoint("other.c2", 9, 0);
    CHECK(kept == 3 && hook_breaks == 13, "one of two breakpoints on a bit removed: %d hits, then %d", kept, hook_breaks - 10 - kept);
    C2_delete(c2);
    c2 = saved;
}

static void safe_reload(void) {
    /* C2_safe_reload: a compile from inside a script call is refused; after it returns, it works */
    const char *src = "int host_recompile(void);\nint depth(int n) { return n ? depth(n - 1) : host_recompile(); }\n"   /* (a loop: run, depth) */
                      "int run(void) { return depth(3); }\nint value(void) { return 1; }\n";
    C2_add_symbol(c2, "host_recompile", (void *)host_recompile);
    C2_safe_reload(c2, 1);
    CHECK(compile(src), "a script that calls the host");
    CHECK(FN(int (*)(void), "run")() == 1 && strstr(inner_error, "can't reload while 2 script functions are running"), "refused: %s", inner_error);
    CHECK(FN(int (*)(void), "value")() == 1, "the program is still the old one");
    CHECK(compile("int value(void) { return 3; }") && FN(int (*)(void), "value")() == 3, "after the call returns: fine");
    C2_safe_reload(c2, 0);
}

static void migrate(void) {
    /* a [[persist]] struct whose type changed moves field by field (both programs import the runtime) */
    const char *v1 = "#import \"runtime\"\n"
                     "enum Class { WARRIOR, MAGE, ROGUE };  struct Item { string name; int count; };\n"
                     "struct Hero { string name; int hp; float speed; Class cls; array(Item) bag; string gone; unsigned lvl : 4; int ids[3]; int tag; };\n"
                     "[[persist]] Hero hero;\n"
                     "void setup(void) { hero.name = string(\"Ada Lovelace, Countess\"); hero.hp = 75; hero.speed = 2.5; hero.cls = ROGUE;\n"
                     "  array_push(hero.bag, (Item){string(\"potion\"), 3}); array_push(hero.bag, (Item){string(\"key\"), 1});\n"
                     "  hero.gone = string(\"a field the next version drops\"); hero.lvl = 9; hero.ids[0] = 1; hero.ids[1] = 2; hero.ids[2] = 3; hero.tag = 7; }\n";
    const char *v2 = "#import \"runtime\"\n"
                     "enum Class { ROGUE = 10, MAGE, WARRIOR, BARD };  struct Item { int count; string name; float weight; };\n"
                     "struct Hero { int level; Class cls; [[clamp(0, 50)]] double hp; string name; array(Item) bag; int speed; short ids[2];\n"
                     "              unsigned char lvl; string tag; bool fresh; };\n"
                     "[[persist]] Hero hero = {.fresh = true, .level = 1};\n"
                     "int check(void) { return hero.level == 1 && hero.cls == ROGUE && hero.hp == 50 && !strcmp(hero.name.data(), \"Ada Lovelace, Countess\") &&\n"
                     "  array_count(hero.bag) == 2 && hero.bag[0].count == 3 && !strcmp(hero.bag[1].name.data(), \"key\") && hero.bag[1].weight == 0 &&\n"
                     "  hero.speed == 2 && hero.ids[0] == 1 && hero.ids[1] == 2 && hero.lvl == 9 && hero.tag.len() == 0 && hero.fresh; }\n";
    CHECK(compile(v1), "the first Hero");
    FN(void (*)(void), "setup")();
    CHECK(compile(v2), "the second Hero");
    CHECK(FN(int (*)(void), "check")(), "moved field by field: names, numbers, enum by name, clamp, array items");
    CHECK(strstr(C2_errors(c2), "'hero.tag' starts again: its type changed from 'int' to 'string'") != NULL, "warning: %s", C2_errors(c2));
    CHECK(compile(v1), "and back again");
    const char *t1 = "#import \"runtime\"\n"
                     "[[tagged]] union Value { int number; string text; array(int) list; };\n"
                     "[[persist]] Value a, b, c;\n"
                     "void setup(void) { a.number = 7; b.text = \"a text long enough for the heap, kept\"; c.list = {1, 2, 3}; }\n";
    const char *t2 = "#import \"runtime\"\n"
                     "[[tagged]] union Value { bool none; string text; array(short) list; double number; };\n"
                     "[[persist]] Value a, b, c;\n"
                     "int check(void) { return a.number == 7 && b.text.len() == 37 && c.list.count() == 3 && c.list[2] == 3; }\n";
    CHECK(compile(t1), "tagged unions");
    FN(void (*)(void), "setup")();
    CHECK(compile(t2) && FN(int (*)(void), "check")(), "a [[tagged]] union moves with the member it holds, by name");
    const char *d1 = "#import \"runtime\"\n"
                     "struct Mob { string name; int hp; };\n"
                     "[[persist]] array(Mob) mobs;  [[persist]] map(int, Mob) by;\n"
                     "void setup(void) { mobs.push((Mob){\"a name that is long enough for the heap\", 5}); by[3].hp = 6; }\n";
    const char *d2 = "#import \"runtime\"\n"
                     "struct Mob { int hp = 100; string name = \"nobody\"; int mana = 40; string kind = \"a kind that is long enough for the heap\"; };\n"
                     "[[persist]] array(Mob) mobs;  [[persist]] map(int, Mob) by;\n"
                     "int check(void) { return mobs[0].hp == 5 && mobs[0].name.len() == 39 && mobs[0].mana == 40 && mobs[0].kind.len() == 39 &&\n"
                     "  by[3].hp == 6 && by[3].name.len() == 0 && by[3].mana == 40 && by[4].hp == 100; }\n";
    CHECK(compile(d1), "before the defaults");
    FN(void (*)(void), "setup")();
    CHECK(compile(d2) && FN(int (*)(void), "check")(), "members added with a default value have it in a container's old items");
    const char *m1 = "#import \"runtime\"\n"
                     "enum Kind { FIRE, ICE };\n"
                     "[[persist]] map(const char *, int) scores;  [[persist]] map(int, Kind) kinds;  [[persist]] set(short) seen;\n"
                     "void fill(void) { map_set(scores, \"ada\", 3); map_set(scores, \"bo\", 7); map_set(kinds, 1, ICE);\n"
                     "  map_set(kinds, 2, FIRE); set_add(seen, 5); set_add(seen, 9); }\n";
    const char *m2 = "#import \"runtime\"\n"
                     "enum Kind { WATER, ICE, FIRE };\n"
                     "[[persist]] map(const char *, double) scores;  [[persist]] map(long long, Kind) kinds;  [[persist]] set(int) seen;\n"
                     "int check(void) { return map_count(scores) == 2 && *map_get(scores, \"bo\") == 7.0 && *map_get(scores, \"ada\") == 3.0 &&\n"
                     "  *map_get(kinds, 1LL) == ICE && *map_get(kinds, 2LL) == FIRE && set_has(seen, 9) && set_count(seen) == 2; }\n";
    CHECK(compile(m1), "maps");
    FN(void (*)(void), "fill")();
    CHECK(compile(m2) && FN(int (*)(void), "check")(), "maps and sets whose types changed move entry by entry");
    const char *s1 = "#import \"runtime\"\n"
                     "[[persist]] map(string, int) ages;  [[persist]] set(string) names;\n"
                     "void fill(void) { ages.set(\"a name much longer than twenty-three bytes\", 3); ages.set(\"bo\", 7);\n"
                     "  names.add(\"another name longer than twenty-three\"); }\n";
    const char *s2 = "#import \"runtime\"\n"
                     "[[persist]] map(string, double) ages;  [[persist]] set(string) names;\n"
                     "int check(void) { names.add(\"another name longer than twenty-three\");\n"
                     "  return ages.count() == 2 && *ages.get(\"a name much longer than twenty-three bytes\") == 3.0 &&\n"
                     "  *ages.get(\"bo\") == 7.0 && names.count() == 1; }\n";
    CHECK(compile(s1), "string keys");
    FN(void (*)(void), "fill")();
    CHECK(compile(s2) && FN(int (*)(void), "check")(), "string keys move with their text");
}

#if defined(__GLIBC__)
static void *on_small_stack(void *ok) {
    C2 *c = C2_new();
    const char *err = C2_compile(c, "small.c2", "#import \"runtime/serial\"\nstruct Hero { string name; int hp; array(int) xs; map(string, int) m; };\n"
                                 "int hp(void) { Hero h = {\"a\", 1}; h.parse(\"{hp: 3}\", NULL); return h.json5().len() ? h.hp : 0; }\n");
    if (*err) printf("  [%s] on 768 KB: %s", mode_name, err);
    else *(int *)ok = ((int (*)(void))C2_get(c, "hp"))() == 3;
    C2_delete(c);
    return NULL;
}
static void small_stack(void) {
    /* the largest module of the runtime, compiled on a small stack: Windows gives a thread 1 MB, and its frames are larger */
    pthread_t t; pthread_attr_t a; int ok = 0;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 768 << 10);
    CHECK(!pthread_create(&t, &a, on_small_stack, &ok), "a thread");
    pthread_join(t, NULL);
    CHECK(ok, "runtime/serial on a 768 KB stack");
}
#endif
static int host_unlink(const char *path) { (void)path; return 42; }
static void sandbox(void) {
    /* C2_sandbox: a script can't delete files or start programs; the host's own symbols still win */
    const char *src = "#include <stdio.h>\n#include <stdlib.h>\nint unlink(const char *p);\n"
                      "int removed(void) { return remove(\"no-such-file\") == -1 && unlink(\"x\") == 42; }\n"
                      "int ran(void) { return system(\"exit 0\"); }\n";
    C2_add_symbol(c2, "unlink", (void *)host_unlink);
    C2_sandbox(c2, 1);
    CHECK(compile(src), "a sandboxed script");
    CHECK(FN(int (*)(void), "removed")(), "remove refused, the host's unlink called");
    CHECK(FN(int (*)(void), "ran")() == -1, "system refused");
    CHECK(*C2_compile(c2, "s.c2", "int getppid(void); int main() { return getppid(); }") != '\0', "nothing else found by name");
    const char *quit = "#include <stdlib.h>\nint steps;\n"
                       "int step(int n) { steps++; if (n == 3) exit(5); if (n == 4) abort(); return n; }\n"
                       "int update(int n) { int r = step(n); steps += 10; return r; }\n";
    CHECK(compile(quit), "a script that exits");
    CHECK(FN(int (*)(int), "update")(1) == 1 && VAR(int, "steps") == 11 && C2_exited(c2, NULL) == 0, "runs as usual");
    int code = 0;
    FN(int (*)(int), "update")(3);
    CHECK(C2_exited(c2, &code) == 1 && code == 5 && VAR(int, "steps") == 12, "exit(5) came back to the host (steps %d)", VAR(int, "steps"));
    CHECK(FN(int (*)(int), "update")(2) == 2 && VAR(int, "steps") == 23 && C2_exited(c2, NULL) == 0, "and the script runs again");
    FN(int (*)(int), "update")(4);
    CHECK(C2_exited(c2, &code) == 2, "abort() came back too");
    C2_sandbox(c2, 0);
    CHECK(compile(src) && FN(int (*)(void), "ran")() == 0, "system runs again with the sandbox off");
}

/* several threads, each compiling and running its own instances; one compiling, others running what it
   made; one with the runtime on demand; C2_thread_end, and compiling after it */
static const char *thr_progs[] = {
    "int main() { return 7; }\n",
    "typedef struct { int x, y; } P;\nint main() { P p = {3, 4}; map(int, int) m = {}; for (int i = 0; i < 100; i++) m[i] = i * i;\n"
    "  string s = f\"{p}\"; int r = m[9] + (int)s.len(); m.free(); return r; }\n",   /* 81 + 18 */
    "void f(void *a) { int x = *(int *)a; if (x > 3) throw(x); }\nint main() { int v = 5; return 40 + try(f, &v); }\n",
    "void gen(void *a) { int *n = a; for (int i = 0; i < 5; i++) { *n += i; co_yield(); } }\n"
    "int main() { int n = 0; void *c = co_create(gen, &n); while (co_resume(c)) {} co_free(c); return n; }\n",
};
static const int thr_want[] = {7, 99, 45, 10};
static int thr_got[6][12];                       /* [thread][round]: main()'s result, -1000: didn't compile */
static C2 *thr_made[4];
static int thr_ran[4];
/* compiled on a thread that then ends, run on this one: its call stack, its throws and the hook are this
   thread's (they were the compiling thread's, freed once it ended) */
static C2 *thr_dbg;
static const char *thr_bt;
static int thr_events;
static void thr_probe(void) { thr_bt = C2_backtrace(); }
static void thr_hook(int ev, void *ud) { (void)ud; if (ev == C2_HOOK_CALL) thr_events++; }
static const char *thr_dbg_src =
    "void probe(void);\nint f(void) {\n  probe();\n  return 1;\n}\n"
    "void g(void *a) { int *x = a; throw(3); *x = 99; }\n"
    "int thrown(void) { int v = 0; int code = try(g, &v); return code * 100 + v; }\n";
static int thr_job(long id) {
    if (id == 20) {                              /* the debug program, compiled here; then this thread ends */
        thr_dbg = C2_new();
        C2_set_debug(thr_dbg, 1);
        C2_add_symbol(thr_dbg, "probe", (void *)thr_probe);
        if (*C2_compile(thr_dbg, "dbg.c2", thr_dbg_src)) { C2_delete(thr_dbg); thr_dbg = NULL; }
        C2_thread_end();
        return 0;
    }
    if (id < 4) {                                /* its own instances, the whole runtime (a snapshot of its own) */
        for (int round = 0; round < 12; round++) {
            C2 *c = C2_new();
            char name[32];
            snprintf(name, sizeof name, "t%ld.c2", id);
            thr_got[id][round] = *C2_compile(c, name, thr_progs[(id + round) % 4]) ? -1000 : C2_run_main(c, 0, NULL);
            C2_delete(c);
        }
    } else if (id == 4) {                        /* the runtime on demand */
        for (int round = 0; round < 12; round++) {
            C2 *c = C2_new();
            C2_runtime(c, 2);
            thr_got[4][round] = *C2_compile(c, "lean.c2", thr_progs[round % 4]) ? -1000 : C2_run_main(c, 0, NULL);
            C2_delete(c);
        }
    } else thr_ran[id - 10] = C2_run_main(thr_made[id - 10], 0, NULL);   /* another thread's */
    if (id <= 4) C2_thread_end();
    return 0;
}
#ifdef _WIN32
static unsigned __stdcall thr_entry(void *a) { return (unsigned)thr_job((long)(intptr_t)a); }
typedef void *thr_t;
static thr_t thr_start(long id) { return (void *)_beginthreadex(NULL, 8 << 20, thr_entry, (void *)(intptr_t)id, 0, NULL); }
static void thr_join(thr_t t) { WaitForSingleObject(t, 0xFFFFFFFFu); CloseHandle(t); }
#else
static void *thr_entry(void *a) { thr_job((long)(intptr_t)a); return NULL; }
typedef pthread_t thr_t;
static thr_t thr_start(long id) {
    pthread_t t;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, 8 << 20);     /* (a compile wants a few MB of stack) */
    pthread_create(&t, &at, thr_entry, (void *)(intptr_t)id);
    pthread_attr_destroy(&at);
    return t;
}
static void thr_join(thr_t t) { pthread_join(t, NULL); }
#endif
static void threads(void) {
    thr_t t[5];
    for (long i = 0; i < 5; i++) t[i] = thr_start(i);
    for (int i = 0; i < 5; i++) thr_join(t[i]);
    for (int i = 0; i < 5; i++)
        for (int r = 0; r < 12; r++) {
            int k = i < 4 ? (i + r) % 4 : r % 4;
            CHECK(thr_got[i][r] == thr_want[k], "thread %d, round %d: program %d gave %d, not %d", i, r, k, thr_got[i][r], thr_want[k]);
        }
    for (int k = 0; k < 4; k++) {                /* compiled here, run on other threads */
        thr_made[k] = C2_new();
        CHECK(!*C2_compile(thr_made[k], "made.c2", thr_progs[k]), "program %d compiles here", k);
    }
    for (long k = 0; k < 4; k++) t[k] = thr_start(10 + k);
    for (int k = 0; k < 4; k++) thr_join(t[k]);
    for (int k = 0; k < 4; k++) {
        CHECK(thr_ran[k] == thr_want[k], "program %d, compiled here, gave %d on another thread", k, thr_ran[k]);
        C2_delete(thr_made[k]);
    }
    t[0] = thr_start(20);                        /* compiled on a thread that has ended, run here */
    thr_join(t[0]);
    CHECK(thr_dbg != NULL, "the debug program compiles on another thread");
    if (!thr_dbg) return;
    int (*f)(void) = (int (*)(void))C2_get(thr_dbg, "f");
    int (*thrown)(void) = (int (*)(void))C2_get(thr_dbg, "thrown");
    thr_bt = NULL;
    f();
    CHECK(thr_bt && strstr(thr_bt, "f() at dbg.c2:3"), "compiled on another thread: the call stack has f (%s)", thr_bt ? thr_bt : "none");
    CHECK(thrown() == 300, "compiled on another thread: a throw leaves at once (%d, not 300)", thrown());
    C2_set_hook(thr_hook, C2_HOOK_CALL, NULL);
    thr_events = 0;
    f();
    C2_set_hook(NULL, 0, NULL);
    CHECK(thr_events >= 1, "compiled on another thread: the hook hears its calls (%d)", thr_events);
    C2_delete(thr_dbg);
}

int main(void) {
    signal(SIGSEGV, on_crash);                   /* (Windows: access violations too) */
    signal(SIGILL, on_crash);
    signal(SIGFPE, on_crash);
    setvbuf(stdout, NULL, _IONBF, 0);
    const char *modes[] = {"jit", "interp", "lazy"};
    for (int m = 0; m < 3; m++) {
        mode_name = modes[m];
        c2 = C2_new();
        if (m == 1) C2_use_interpreter(c2, 1);
        if (m == 2) C2_set_lazy(c2, 1);
        printf("reload: at [%s] basics\n", mode_name); basics();
        printf("reload: at [%s] persist\n", mode_name); persist();
        printf("reload: at [%s] closures\n", mode_name); closures();
        printf("reload: at [%s] keep_previous\n", mode_name); keep_previous();
        printf("reload: at [%s] on_reload\n", mode_name); on_reload();                                         /* (starts a fresh C2) */
        printf("reload: at [%s] coroutines\n", mode_name); coroutines();
        printf("reload: at [%s] many\n", mode_name); many();
        printf("reload: at [%s] reflected\n", mode_name); reflected();
#if defined(__GLIBC__)
        printf("reload: at [%s] small stack\n", mode_name); small_stack();
#endif
        printf("reload: at [%s] sandbox\n", mode_name); sandbox();
        printf("reload: at [%s] migrate\n", mode_name); migrate();
        printf("reload: at [%s] safe_reload\n", mode_name); safe_reload();
        printf("reload: at [%s] guard\n", mode_name); guard();
        printf("reload: at [%s] arena\n", mode_name); arena();
        printf("reload: at [%s] many arenas\n", mode_name); many_arenas();
        printf("reload: at [%s] host_api\n", mode_name); host_api();
        printf("reload: at [%s] host_allocator\n", mode_name); host_allocator();
        C2_delete(c2);
    }
    mode_name = "threads";
    printf("reload: at [threads]\n"); threads();
    printf("reload: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
