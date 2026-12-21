void test(int i) {
	goto l2;
	l1: goto l3;
	l2: goto l1;
	l3:
	l1:
	return;
}
