/* C code includes the header its OS has (<unistd.h> or <direct.h>); the other OS gets C2's stand-in */
#include <stdio.h>
#include <unistd.h>
#include <direct.h>
#include <strings.h>
int main(void) {
    char cwd[512];
    printf("%d %d %d\n", getcwd(cwd, sizeof cwd) != NULL, _getcwd(cwd, 512) != NULL, strcasecmp("A", "a"));
    return 0;
}
