int printf(const char *, ...);
int bar(int x) {
	return x * 2;
}
int foo(int x) {
	if (x) {
		int a[x];
		a[0] = x;
		__attribute__((musttail)) return bar(x);
	}
	return x;
}
int main() {
	printf("%d\n", foo(21));
	return 0;
}
