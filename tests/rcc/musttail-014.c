int printf(const char *, ...);
void dtor(int *x)
{
	printf("%d\n", *x);
}
int bar(int x) {
	return x * 2;
}
int foo(int x) {
	int y __attribute__((cleanup(dtor))) = 24;
	__attribute__((musttail)) return bar(x);
}
int main() {
	printf("%d\n", foo(21));
	return 0;
}
