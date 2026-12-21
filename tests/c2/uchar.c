// <uchar.h>: C11's char16_t and char32_t (what u"" and U"" strings are made of), C23's char8_t, and the
// conversions: UTF-8 on every OS, whatever the locale
#include <uchar.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
int main(void) {
    char16_t a[] = u"h\u00e9";
    char32_t b[] = U"z\U0001F600";
    char8_t c[] = u8"ok";
    char16_t d = u'x';
    char32_t e = U'\U0001F600';
    printf("%d %d %d %d\n", (int)sizeof a, (int)sizeof b, (int)sizeof c, (int)sizeof(mbstate_t) >= 8);
    printf("%d %ld %d %ld\n", a[1], (long)b[1], d, (long)e);
    size_t (*f)(char *, char32_t, mbstate_t *) = c32rtomb;
    printf("%d\n", f != 0);

    const char *text = "h\u00e9\u20ac\U0001F600";       // 1, 2, 3 and 4 bytes
    size_t left = strlen(text) + 1, r;
    mbstate_t st = {0};
    char32_t c32;
    for (const char *p = text; (r = mbrtoc32(&c32, p, left, &st)) != 0; p += r, left -= r) printf("%x:%d ", (unsigned)c32, (int)r);
    printf("\n");
    char16_t c16;                                         // the last one: two halves, the second -3
    left = strlen(text) + 1;
    for (const char *p = text; (r = mbrtoc16(&c16, p, left, &st)) != 0; ) {
        printf("%x:%d ", c16, (int)r);
        if (r != (size_t)-3) p += r, left -= r;
    }
    printf("\n");
    char out[8], back[16] = "";
    char16_t pair[] = u"\U0001F600!";
    for (int i = 0; pair[i]; i++) { r = c16rtomb(out, pair[i], &st); printf("%d ", (int)r); strncat(back, out, r); }
    printf("%d %d\n", !strcmp(back, "\U0001F600!"), (int)c32rtomb(out, 0x20AC, &st));
    printf("%d ", (int)mbrtoc32(&c32, "\xe2\x82", 2, &st));   // unfinished, then its last byte
    r = mbrtoc32(&c32, "\xac", 1, &st);
    printf("%d %x\n", (int)r, (unsigned)c32);
    errno = 0;                                            // an overlong '/', a surrogate, a stray byte
    int bad = (int)mbrtoc32(&c32, "\xc0\xaf", 2, &st) + (int)mbrtoc32(&c32, "\xed\xa0\x80", 3, &st)
            + (int)mbrtoc32(&c32, "\x80", 1, &st) + (int)c32rtomb(out, 0xD800, &st);
    printf("%d %d\n", bad, errno == EILSEQ);
    return 0;
}
