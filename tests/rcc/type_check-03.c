void test(void) {
	double s = 2.0, *p = (void*)(0);
	int i = 10;
	s = s ? s : i;
	s = s ? s : p;
}
