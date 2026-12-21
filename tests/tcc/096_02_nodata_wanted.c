void foo() {
    if (0) {
	static short w = (int)&foo; /* initializer not computable */
    }
}
