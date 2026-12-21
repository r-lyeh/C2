void f(int i) {
}
void test(void) {
	int i;
	f(5);
	f(6.5);
	f(i);
	f(&i);
}
