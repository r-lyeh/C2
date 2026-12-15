// <uchar.h>: C11's char16_t and char32_t (what u"" and U"" strings are made of), C23's char8_t, and the
// C library's conversions declared
#include <uchar.h>
#include <stdio.h>
int main(void) {
    char16_t a[] = u"h\u00e9";
    char32_t b[] = U"z\U0001F600";
    char8_t c[] = u8"ok";
    char16_t d = u'x';
    char32_t e = U'\U0001F600';
    printf("%d %d %d %d\n", (int)sizeof a, (int)sizeof b, (int)sizeof c, (int)sizeof(mbstate_t) >= 8);
    printf("%d %ld %d %ld\n", a[1], (long)b[1], d, (long)e);
    size_t (*f)(char *, char32_t, mbstate_t *) = c32rtomb;   // declared, the C library's
    printf("%d\n", f != 0);
    return 0;
}
