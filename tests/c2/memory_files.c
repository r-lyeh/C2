// C2_set_file(): headers, modules and scripts that a host has in memory, not on disk  (c2 -C: skipped: it embeds c2)
#include <stdio.h>
struct C2;
struct C2 *C2_new(void);
void C2_delete(struct C2 *);
void C2_set_file(struct C2 *, const char *name, const char *text);
void C2_runtime(struct C2 *, int on);
void C2_add_file(struct C2 *, const char *path);
const char *C2_compile(struct C2 *, const char *name, const char *source);
const char *C2_compile_file(struct C2 *, const char *path);
int C2_run_main(struct C2 *, int argc, char **argv);
static struct C2 *c2;
static void run(const char *err) { if (*err) printf("%s", err); else C2_run_main(c2, 0, NULL); fflush(stdout); }
int main(void) {
    c2 = C2_new();
    C2_set_file(c2, "api/engine.h", "#pragma once\n#include \"types.h\"\n#include \"../shared.h\"\nstatic vec2 at(float x) { vec2 v = {x, SHARED}; return v; }\n");
    C2_set_file(c2, "api/types.h", "typedef struct { float x, y; } vec2;\n");
    C2_set_file(c2, "./shared.h", "#define SHARED 7\n");
    C2_set_file(c2, "util.c", "int twice(int x) { return 2 * x; }\n");
    C2_set_file(c2, "words.txt", "hey");
    const char *game = "#include <stdio.h>\n#include <api/engine.h>\n#include \"api\\\\engine.h\"\nint twice(int);\n"
                       "const char w[] = {\n#embed \"words.txt\"\n, 0};\n"
                       "int main(void) { vec2 v = at(2); printf(\"%g %g %d %s\\n\", v.x, v.y, twice(21), w); return 0; }\n";
    C2_set_file(c2, "levels/game.c", game);
    C2_add_file(c2, "util.c");
    run(C2_compile_file(c2, "levels/game.c"));
    run(C2_compile(c2, "levels/a.c", "#include <stdio.h>\n#include \"shared.h\"\nint main(void) { printf(\"%d\\n\", SHARED); return 0; }\n"));
    C2_set_file(c2, "shared.h", "#define SHARED 8\n");     // another text
    run(C2_compile(c2, "levels/a.c", "#include <stdio.h>\n#include \"shared.h\"\nint main(void) { printf(\"%d\\n\", SHARED); return 0; }\n"));
    C2_set_file(c2, "api/types.h", "typedef struct { float x y; } vec2;\n");   // its mistakes are named as ever
    run(C2_compile_file(c2, "levels/game.c"));
    C2_set_file(c2, "shared.h", NULL);                     // gone
    run(C2_compile(c2, "a.c", "#include \"shared.h\"\nint main(void) { return 0; }\n"));
    C2_delete(c2);
    c2 = C2_new();
    C2_runtime(c2, 0);
    C2_set_file(c2, "ui.c2", "[[export]] int width() { return 320; }\n");
    run(C2_compile(c2, "b.c2", "#include <stdio.h>\n#import \"ui\"\nint main() { printf(\"%d\\n\", ui.width()); return 0; }\n"));
    C2_delete(c2);
    return 0;
}
