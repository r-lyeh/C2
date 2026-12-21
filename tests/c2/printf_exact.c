/* printf (stb_sprintf 2.0): the digits C asks for, ties to even, wide text as UTF-8, %Lf, lengths, pointers */
#include <stdio.h>
#include <wchar.h>
#include <limits.h>
int main(void) {
    printf("%g %g %.0f %.0f %.2f %5.1f|\n", 1.015625, 1.015635, 0.5, 1.5, 0.125, 2.25);
    printf("%f %f\n", 1.4e19, 9007199254740993.0);
    printf("%.17g %.17g %.17e\n", 0.1 + 0.2, 1e23, 5e-324);
    printf("%.20f %.*f %.25Lf\n", 0.1, 19, 0.3, (long double)0.1);              // more than 17 digits: the system's
    printf("%Lf %.3Lg %Le %f\n", (long double)1.5, (long double)2.0 / 3, (long double)1e100, 1.0);
    printf("%a %.2a %A\n", 1.0, 1.999, 0.1);
    printf("[%ls] [%8ls] [%-4lc] [%.3ls]\n", L"h\u00e9llo \u20ac", L"ab", (wint_t)L'\u20ac', L"abcdef");
    printf("%p %p %s\n", (void *)0x1234, (void *)0, (char *)0);
    printf("%d %lld %hhd %hd %'d %#o %#x\n", INT_MIN, LLONG_MIN, 300, 70000, 1234567, 8, 255);
    char b[8]; int n = snprintf(b, sizeof b, "%s", "longer than eight"); printf("%d %s|", n, b);
    printf(" %d|", snprintf(b, (size_t)-1 >> 1, "%d", 42)); printf(" %s\n", b);
    printf("%s %.3s %-20s|%20s|\n", "a string of more than sixteen bytes", "abcdef", "left", "right");
    return 0;
}
