int printf(const char *, ...);
int bar(int x, int y) {
	return x * y;
}
int foo(int x) {
	__attribute__((musttail)) return bar(x, 2);
}
int main() {
	printf("%d\n", foo(21));
	return 0;
}
