int printf(const char *, ...);
int bar(int *x) {
	return *x * 2;
}
int foo(int *x) {
	int y = *x;
	__attribute__((musttail)) return bar(&y);
}
int main() {
	int x = 21;
	printf("%d\n", foo(&x));
	return 0;
}
