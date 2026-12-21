char a[10];
void f() {}
struct {int x;} z;
void test(int i, double d, char *s) {
	!i;
	!d;
	!s;
	!a;
	!z;
	!f();
}
