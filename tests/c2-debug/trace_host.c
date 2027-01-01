// C2_set_trace_name(): a host names the pointers that --trace writes  (c2 -C: skipped: it embeds c2)
#include <stdio.h>
#include <string.h>
struct C2;
struct C2 *C2_new(void);
void C2_delete(struct C2 *);
const char *C2_compile(struct C2 *, const char *name, const char *source);
int C2_run_main(struct C2 *, int argc, char **argv);
void C2_add_symbol(struct C2 *, const char *name, void *address);
void C2_set_trace(struct C2 *, const char *names);
void C2_set_trace_name(int (*name)(char *out, int size, const char *type, void *pointer));
struct player { int hp; } one = {10};
struct player *get(void) { return &one; }
int name(char *out, int size, const char *type, void *p) { return p == &one && !strcmp(type, "player") && snprintf(out, size, "Player#1"); }
int main(void) {
    const char *source = "struct player { int hp; }; struct player *get(void);\n"
                         "int heal(struct player *who, int by) { return who->hp += by; }\n"
                         "int main(void) { struct player two = {1}; heal(get(), 5); heal(&two, 6); return 0; }\n";
    struct C2 *c2 = C2_new();
    C2_add_symbol(c2, "get", (void *)get);
    C2_set_trace(c2, "heal");
    C2_set_trace_name(name);
    const char *err = C2_compile(c2, "script.c", source);
    if (*err) puts(err); else C2_run_main(c2, 0, NULL);
    printf("%d\n", one.hp);
    C2_delete(c2);
    return 0;
}
