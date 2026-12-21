#if defined(__i386__) || defined(__x86_64__)
# define REG __asm__("r0")
#elif defined(__aarch64__)
# define REG __asm__("x0")
#else
# define REG
#endif
register int x6 REG;
