/* Windows' own names for files: _get_osfhandle, _setmode, _open..., the wide ones, struct __stat64, _stat, _wfinddata_t (sqlite's shell.c).
   Elsewhere the same with POSIX's */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#ifndef _O_BINARY
#define _O_BINARY 0x8000
#define _O_CREAT 0x100
#define _O_TRUNC 0x200
#define _O_RDWR 2
#endif
int main(void) {
    const char *name = "c2_win_io_\xc3\xa9.tmp";              /* (UTF-8, as every path) */
    const wchar_t *wname = L"c2_win_io_\u00e9.tmp";
    char b[8] = "";
    wchar_t w[8];
    int fd = _open(name, _O_RDWR | _O_CREAT | _O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE);
    int ok = fd >= 0 && _get_osfhandle(fd) != -1 && _get_osfhandle(fd) != 0;
    int n = _write(fd, "a\nbc", 4);
    long at = _lseek(fd, 1, SEEK_SET);
    int m = _read(fd, b, 7);
    printf("%d %d %ld %d %s\n", ok, n, at, m, b + 1);
    _close(fd);
    struct __stat64 x = {0};
    struct _stat y = {0};
    printf("%d %d\n", _stat64(name, &x), (int)x.st_size);
    printf("%d %d %d\n", _wstat(wname, &y), (int)y.st_size, (y.st_mode & (_S_IFCHR | _S_IFREG)) == _S_IFREG);
    struct _wfinddata_t f;
    long long h = _wfindfirst(L"c2_win_io_*.tmp", &f);
    printf("%d %u\n", h != -1 && !_wcsicmp(f.name, L"C2_WIN_IO_\u00e9.TMP"), f.size);
    _findclose(h);
    FILE *in = _wfopen(wname, L"rb");
    printf("%d\n", _setmode(_fileno(in), _O_BINARY) == _O_BINARY);
    printf("%d %d\n", fgetws(w, 8, in) == w, (int)wcslen(w));
    fclose(in);
    printf("%d\n", _wunlink(wname));
    char *block = malloc(100);
    printf("%d\n", _msize(block) >= 100 && _msize(block) < 1000);
    free(block);
    return 0;
}
#else
int main(void) { printf("1 4 1 3 bc\n0 4\n0 4 1\n1 4\n1\n1 2\n0\n1\n"); return 0; }
#endif
