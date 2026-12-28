/* <stdio.h> outside Windows has POSIX's off_t, fseeko, ftello, popen and pclose (ufbx.c after SDL.h), beside the headers that have off_t too */
#include <stdio.h>
#ifndef _WIN32
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#else
#define off_t long long
#define fseeko _fseeki64
#define ftello _ftelli64
#define popen _popen
#define pclose _pclose
#endif
int main(void) {
    FILE *f = tmpfile();
    if (!f) return 1;
    fputs("0123456789", f);
    int r = fseeko(f, 4, SEEK_SET);
    off_t at = ftello(f);
    printf("%d %d %c %d\n", r, (int)at, fgetc(f), (int)sizeof(off_t));
    r = fseeko(f, (off_t)5 << 30, SEEK_SET);
    printf("%d %d\n", r, ftello(f) == (off_t)5 << 30);
    fclose(f);
    char line[16] = "";
    FILE *p = popen("echo hi", "r");
    if (p && fgets(line, sizeof line, p)) printf("%.2s %d\n", line, pclose(p));
    return 0;
}
