int printf(const char *, ...);
int bar(x)
int x;
{
	return x * 2;
}
int foo(int x) {
	__attribute__((musttail)) return bar(x);
}
int main() {
	printf("%d\n", foo(21));
	return 0;
}
