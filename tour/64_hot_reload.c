// This is a .C file
//
// Hot reload: the host compiles a new version of the script while it runs, and [[persist]] globals keep
// their values across it.  A persisted struct moves field by field, matched by name, so the new version
// can add fields (they start as the new initializer has them: level 0 here).  Plain C; runs under c2 like 63_embedding.c.
// c2 -C: skipped (the API is c2's, not c2_rt's)

#include <stdio.h>
#include "../c2.h"

static const char *v1 =
    "struct Hero { int hp; int gold; };\n"
    "[[persist]] Hero hero = {100, 0};\n"
    "[[persist]] int ticks;\n"
    "void tick(void) { ticks++; hero.gold += 5; }\n"
    "void show(void) { printf(\"v1: tick %d, hp %d, gold %d\\n\", ticks, hero.hp, hero.gold); }\n";

static const char *v2 =                              // edited while running: a new field, other rules
    "struct Hero { int hp; int gold; int level; };\n"
    "[[persist]] Hero hero = {100, 0};\n"
    "[[persist]] int ticks;\n"
    "void tick(void) { ticks++; hero.gold += 50; hero.level = 1 + hero.gold / 100; }\n"
    "void show(void) { printf(\"v2: tick %d, hp %d, gold %d, level %d\\n\", ticks, hero.hp, hero.gold, hero.level); }\n";

static void run(C2 *c2, int n) {
    void (*tick)(void) = (void (*)(void))C2_get(c2, "tick");   // look them up again after each compile
    void (*show)(void) = (void (*)(void))C2_get(c2, "show");
    for (int i = 0; i < n; i++) tick();
    show();
}

int main(void) {
    C2 *c2 = C2_new();
    const char *err = C2_compile(c2, "game.c2", v1);
    if (*err) { printf("%s", err); return 1; }
    run(c2, 3);                                      // v1: tick 3, hp 100, gold 15
    err = C2_compile(c2, "game.c2", v2);             // the reload: ticks and hero carry over
    if (*err) { printf("%s", err); return 1; }
    run(c2, 2);                                      // v2: tick 5, hp 100, gold 115, level 2
    C2_delete(c2);
    return 0;
}
