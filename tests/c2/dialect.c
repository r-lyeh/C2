/* .c file: plain C, the C² extensions are off */
#if !defined(__C2C__) || defined(__C2__)
#error "__C2C__ must be defined, __C2__ must not (C, not C²)"
#endif
int main(void) { return 0; }
