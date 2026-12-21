void foo() {
    if (1) {
	static short w = (int)&foo; /* initializer not computable */
    }
}
