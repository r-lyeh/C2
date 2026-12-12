// ((char *)&d)[i]: d's address taken (the parentheses close the cast, not the &)
#include <stdio.h>
int main(void) {
    double d = 1;
    long long b = 0;
    for (int cn = 0; cn < 8; cn++) ((char *)&b)[cn] = ((char *)&d)[cn];   // (stb_sprintf's STBSP__COPYFP)
    printf("%llx %d\n", (unsigned long long)b, ((char *)&d)[7]);
    return 0;
}
