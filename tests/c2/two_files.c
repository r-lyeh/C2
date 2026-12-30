// a program's second file is named as it was given, not by its whole path (nor with \\ for each \)
#include <stdio.h>
#include <string.h>
const char *second(void);
int main(void) {
    const char *a = __FILE__, *b = second(), *end = strstr(a, "two_files.c");
    puts(end && !strncmp(a, b, (size_t)(end - a)) && !strstr(b, "\\\\") ? "ok" : b);
    return 0;
}
