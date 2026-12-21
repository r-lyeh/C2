__attribute__((musttail)) int bar(int x) {
	return x * 2;
}
int foo(int x) {
	return bar(x);
}
int main() {
	foo(21);
	return 0;
}
