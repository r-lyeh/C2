// GCC takes #import for an #include once; here it would hide that C²'s own, which also loads libraries, is for .c2 files
#import "headers/none.h"
int main(void) { return 0; }
