// This is a .C file
//
// A host program, the other side of C²: a game or editor compiles scripts while it runs, calls them,
// debugs them, and survives their crashes.  This one is plain C, and runs under c2 itself (which offers
// its own API to the programs it runs); a real host builds c2.h into itself (C2_IMPLEMENTATION) (see docs/EMBEDDING.md).
// c2 -C: skipped (the API is c2's, not c2_rt's)

#include <stdio.h>
#include <string.h>
#include "../c2.h"

static void on_break(int event, void *ud) {          // the debugger's hook: the script is paused here
    (void)event; (void)ud;
    C2FrameInfo fr;
    C2_frame(0, &fr);
    printf("  paused at %s:%d in %s():", fr.file, fr.line, fr.func);
    for (int i = 0; i < fr.nlocals; i++) printf("  %s", C2_local_text(0, i));
    printf("\n");
}

static int (*crash)(void);
static void call_crash(void *ud) { *(int *)ud = crash(); }

int main(void) {
    C2 *c2 = C2_new();
    C2_set_debug(c2, 1);                             // a call stack, for the hook and crash reports
    C2_list_functions(c2, 1);                        // the script's functions, by name
    const char *err = C2_compile(c2, "game.c",
        "int fight(int rounds) {\n"
        "    int hp = 100;\n"
        "    for (int r = 0; r < rounds; r++)\n"
        "        hp -= 30;\n"
        "    return hp;\n"
        "}\n"
        "int oops(void) { int *p = 0; return *p; }\n");
    if (*err) { printf("%s", err); return 1; }

    int n;                                           // what the script offers
    const C2Function *fn = C2_functions(c2, &n);
    for (int i = 0; i < n; i++) printf("%s\n", fn[i].signature);

    int (*fight)(int) = (int (*)(int))C2_get(c2, "fight");
    C2_breakpoint("game.c", 4, 1);                   // stop on line 4, each time
    C2_set_hook(on_break, C2_HOOK_BREAK, NULL);
    printf("fight(2) = %d\n", fight(2));
    C2_set_hook(NULL, 0, NULL);

    crash = (int (*)(void))C2_get(c2, "oops");       // a crash comes back as an error
    int r;
    printf("Expected runtime crash: %s", C2_guard(c2, call_crash, &r));

    C2_compile(c2, "game.c", "int fight(int rounds) { return undefined; }\n");   // errors as records
    const C2Diagnostic *d = C2_diagnostics(c2, &n);
    for (int i = 0; i < n; i++) printf("Expected compile error: %s:%d:%d: %s\n", d[i].file, d[i].line, d[i].column, d[i].message);
    C2_delete(c2);
    return 0;
}
