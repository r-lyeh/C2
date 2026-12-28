/* <wchar.h>'s multibyte conversions: UTF-8, whatever the locale (dr_wav.h and dr_mp3.h need them) */
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <uchar.h>
int main(void) {
    setlocale(LC_ALL, "C.UTF-8");                          /* (gcc's; c2 needs none) */
    const char *text = "a\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80z", *s = text;
    int pair = sizeof(wchar_t) == 2;                       /* (Windows: the last but one takes two) */
    mbstate_t st;
    wchar_t w[16];
    char back[32];
    memset(&st, 0, sizeof st);
    int n = (int)mbsrtowcs(NULL, &s, 0, &st) - pair;
    printf("%d %d ", n, s == text);
    n = (int)mbsrtowcs(w, &s, 16, &st) - pair;
    printf("%d %d %x %x\n", n, s == NULL, (unsigned)w[1], (unsigned)w[2]);
    const wchar_t *p = w;
    n = (int)wcsrtombs(NULL, &p, 0, &st);
    printf("%d %d ", n, p == w);
    n = (int)wcsrtombs(back, &p, sizeof back, &st);
    printf("%d %d %d\n", n, p == NULL, strcmp(back, text));
    p = w;
    n = (int)wcsrtombs(back, &p, 5, &st);                  /* (the euro sign doesn't fit whole) */
    printf("%d %d\n", n, (int)(p - w));
    s = text;
    n = (int)mbsrtowcs(w, &s, 2, &st);
    printf("%d %d %d\n", n, (int)(s - text), mbsinit(&st) != 0);
    wchar_t one = 0;
    n = (int)mbrtowc(&one, "\xc3", 1, &st);
    printf("%d %d ", n, mbsinit(&st) != 0);
    n = (int)mbrtowc(&one, "\xa9", 1, &st);
    printf("%d %x %d\n", n, (unsigned)one, (int)mbrlen("\xe2\x82\xac", 3, &st));
    n = (int)mbrtowc(&one, "", 1, &st);
    printf("%d ", n);
    n = (int)mbrtowc(&one, "\xff", 1, &st);
    printf("%d %d\n", n, (int)wcrtomb(back, 0xe9, NULL));
    memset(&st, 0, sizeof st);
    s = "ok\xff";
    n = (int)mbsrtowcs(w, &s, 16, &st);
    printf("%d %d\n", n, *s == '\xff');
    return 0;
}
