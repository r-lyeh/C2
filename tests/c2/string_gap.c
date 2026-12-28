/* Pieces of a string with a long gap between them: the line numbers after it stay right, too */
#include <stddef.h>
#include <stdio.h>
int main(void) {
    const char *z = "one"
        ""
        /* a comment
         *
         *
         *
         *
         *
         *
         *
         *
         */
        " two"


#if 0
        " no"









#endif
        " three";
    printf("%s %d\n", z, __LINE__);
    printf("%d\n", (int)(sizeof("a" /*









    */ L"b") / sizeof(wchar_t)));
    return 0;
}
