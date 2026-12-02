# Literate: `c2 literate.md`

The ```` ```c2 ```` blocks of a Markdown file are one program, in their order; the rest of the text
is left out, and messages name this file's own lines.  (c2 -i: skipped is not needed; this line is prose.)

A type first:

```c2
struct Hero { string name; int hp; };
```

A block marked `skip` is shown, not compiled:

```c2 skip
Hero h = this is only an excerpt;
```

Blocks of other languages are left out too:

```sh
c2 literate.md
```

Then a method, with a default argument:

```c2
void Hero_hit(Hero *h, int damage = 10) { h.hp -= damage; }
```

And `main`, the program's output after it:

```c2
int main() {
    Hero h = {"Ada", 100};
    h.hit();
    h.hit(damage: 25);
    puts(f"{h.name} has {h.hp} hp");
    printf("%s:%d\n", __FILE__, __LINE__);    // this file, this line
}
```

Output:

```text
Ada has 65 hp
literate.md:38
```
