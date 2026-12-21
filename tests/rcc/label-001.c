void test(int i) {
	goto l2;
	l2: goto l1;
	l1: goto l3;
	l3: return;
}
