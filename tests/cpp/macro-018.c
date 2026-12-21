#define A(_) \
	_(a) \
	_(b) \
	_(c)
#define B(x) \
	#x,
static const char *s[] = {
	A(B)
};
