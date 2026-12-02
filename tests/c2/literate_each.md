// flags: --each
# `c2 --each`: each block a program, checked against its output

// c2 -C: skipped (--each runs the blocks itself)

```c2
int main() { puts("one"); }
```

Output:

```text
one
```

A block marked `cont` joins the one before it:

```c2
int twice(int x) { return 2 * x; }
```

```c2 cont
int main() { printf("%d\n", twice(21)); }
```

```text
42
```

A block without an output block isn't run:

```c2
int main() { return 1; }
```

A file the programs after it use, `// file: NAME` first:

```c2
// file: lib/greet.c2
void greet(const char *who) [[export]] { printf("hello, %s\n", who); }
```

```c2
#import "lib/greet"
int main() { greet("file"); }
```

```text
hello, file
```
