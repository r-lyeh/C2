// This is a .C file
//
// The sandbox: a script from a mod or a user can't delete or write files, start programs or load
// libraries (those calls fail, errno EPERM), and its exit() or abort() ends the script, not the host.
// What the script may reach is what the host gives it (C2_add_function).  A guard against mistakes and
// casual misuse, not a security boundary: C code can still write anywhere in memory.
// c2 -C: skipped (the API is c2's, not c2_rt's)

#include <stdio.h>
#include "../c2.h"

static int host_score;
static void add_score(int n) { host_score += n; }

int main(void) {
    C2 *c2 = C2_new();
    C2_sandbox(c2, 1);
    C2_add_function(c2, "void add_score(int n);", (void *)add_score);   // the one door the host opens
    const char *err = C2_compile(c2, "mod.c2",
        "int try_harm(void) {\n"
        "    int removed = remove(\"save.dat\");\n"
        "    FILE *f = fopen(\"save.dat\", \"w\");\n"
        "    int ran = system(\"echo hi\");\n"
        "    printf(\"remove %d, fopen %s, system %d\\n\", removed, f ? \"opened\" : \"refused\", ran);\n"
        "    add_score(10);\n"
        "    exit(3);\n"
        "    return 0;\n"
        "}\n");
    if (*err) { printf("%s", err); return 1; }
    int (*try_harm)(void) = (int (*)(void))C2_get(c2, "try_harm");
    try_harm();
    int code;
    if (C2_exited(c2, &code)) printf("the script called exit(%d); the host carries on, score %d\n", code, host_score);
    C2_delete(c2);
    return 0;
}
