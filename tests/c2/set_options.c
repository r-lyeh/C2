// C2_set_options(): the c2 command's options as one text, for a program that embeds C²  (c2 -C: skipped: it embeds c2)
#include <stdio.h>
struct C2;
struct C2 *C2_new(void);
void C2_delete(struct C2 *);
const char *C2_set_options(struct C2 *, const char *options);
const char *C2_compile(struct C2 *, const char *name, const char *source);
int C2_run_main(struct C2 *, int argc, char **argv);
int main(void) {
    const char *source = "#include <stdio.h>\n#include <string.h>\nconst char *C2_backtrace(void);\nint main() { printf(\"%d, %s, %s, call stack: %s\\n\", LEVEL, NAME, ONE, strstr(C2_backtrace(), \"game.c2:\") ? \"yes\" : \"no\"); fflush(stdout); return 0; }\n";
    const char *good[] = {"-DLEVEL=3 -D NAME='\"two words\"' -g -eager -O1 -DONE='\"1\"'",
                          "  -DONE='\"1\"'\n\t'-DNAME=\"C:/a dir\"' -DLEVEL=4 -i -j1 -lm "};
    for (int i = 0; i < 2; i++) {
        struct C2 *c2 = C2_new();
        const char *err = C2_set_options(c2, good[i]);
        if (*err) puts(err);
        err = C2_compile(c2, "game.c2", source);
        if (*err) puts(err); else C2_run_main(c2, 0, NULL);
        C2_delete(c2);
    }
    const char *all[] = {"", "-g -frobnicate -gg", "-g game.c2", "-I", "-I \"3rd dir", "-l no_such_library_3", "-load x.h", "-C", "-D"};
    struct C2 *c2 = C2_new();
    for (int i = 0; i < 9; i++) printf("[%s] %.44s\n", all[i], C2_set_options(c2, all[i]));
    C2_delete(c2);
    return 0;
}
