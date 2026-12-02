# Several `main()`s in a literate file

A literate file's blocks are one program, and a program may have several `main()`s: they all run,
in order (chapter 3), so each part of a tutorial can bring its own.

```c2
int main() { puts("part one: setup"); return 0; }
```

Some prose between them.

```c2
int main() { puts("part two: the game"); return 0; }
```
