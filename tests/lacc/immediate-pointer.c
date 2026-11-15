int printf (const char *, ...);

struct point {
  long long x, y;
} p;

static long long offset = (long long) &((struct point *) 0x8)->y;

int main (void) {
  int *ptr = &*((int *) 0x601044);
  /* C²: 21 with head zeros (MSVC's %p, and stb_sprintf's everywhere), 13 with glibc's "0x601044" */
  int n = printf ("%p, %lld\n", ptr, offset);
  return n != 21 && n != 13;
}
