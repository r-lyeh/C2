int test1(int c) {
	if (c) c = 100;
	return c;
}
int test2(int c) {
	if (c) {
		c++;
	} else {
		c = 42;
	}
	return c;
}
