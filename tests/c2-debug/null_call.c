// flags: -gg
// c2 -gg: a NULL function pointer, called
#include <stdio.h>
struct button { const char *text; void (*click)(int); };
static void hello(int n) { printf("hello %d\n", n); }
int main(void) {
    struct button b[2] = {{"a", hello}, {"b"}};
    for (int i = 0; i < 2; i++) b[i].click(i);
    return 0;
}
