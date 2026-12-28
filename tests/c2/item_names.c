/* Locals named as items of the generated code are (proto_NAME, _strN): the compiler looked for a free name for one forever */
#include <stdio.h>
int f(int proto_a, int _str1) { int proto_b = proto_a, _str = _str1; { int _str = 3, proto_b = 4; int *p = &proto_b; *p += _str; proto_a += proto_b; } int *q = &_str; return proto_a + *q + proto_b; }
int main(void) { int proto_count = 2, *p = &proto_count; int _strings[3] = {1, 2, 3}; printf("%d %d %d\n", *p, _strings[1], f(1, 2)); return 0; }
