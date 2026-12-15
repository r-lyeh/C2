/* qcc's tests: each defines test(), 0 when it passed (their own main.c prints in colour, needs -DTEST_NAME) */
int test(void);
int main(void) { return test(); }
