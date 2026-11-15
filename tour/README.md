# The C² tour

One feature per file, in a few lines each, in teaching order: every demo uses only what the earlier ones
showed, plus one new idea, and related ideas sit next to each other.  Read them in order.  A file may
have several `main()`s: they all run, one after another (demo_05).

- 01-04: C as it is now: no `#include`s, zeroed locals, the C23 preprocessor, headers that keep their
  macros.
- 05-11: entry points and data: several `main()`s, short type names, `auto`/`typeof`, enums as types,
  number literals and `constexpr`, multi-character constants, `({ })`, casts written as calls.
- 12-13: control flow: `if` with a declaration, `for (T x : things)` and ranges `0..n`.
- 14-22: functions: `f()` meaning `f(void)`, nested functions, overloading, default and named arguments
  (also on function pointers), exact array lengths, one call per argument with `...`, attributes
  (`[[nodiscard]]`, `[[unroll]]`, `[[unclear]]`, `[[tail]]`).
- 23-32: structs and objects: struct names as types, `.` on pointers, constructors, methods (`x.f()` is
  `T_f(x)`, `21.twice()` is `int_twice(21)`), destructors, operators, copies, structs that own things.
- 33-34: modules: `[[export]]` and `#import`, qualified and aliased names.
- 35-42: the runtime (always there in a `.c2` file): string, its operators, searching and
  splitting, f-strings, array, map, set, and the words the three containers share (`count()`, `has()`,
  `find()`, `copy()`, `clear()`...).
- 43-47: reflection: `x.print()`, `f"{x}"` for a whole struct, `each_member`; saving and loading as
  JSON5 or XML; documents read by path; `eval()`; globals found by name and changed from text.
- 48-51: leaving code midway: try/throw, stack traces and asserts, `defer`, coroutines.
- 52-54: `countof`, hooks at every function's entry, `[[weak]]` defaults a program replaces.
- 55-57: SDL3 opening a window: by hand with `dlopen`/`dlsym`, from plain C with a small header and
  `#pragma comment(lib, ...)` (a `.c` file), or from C² with `#import "SDL3"` and SDL3's own
  `<SDL3/SDL.h>`.  They need SDL3, so `make test` skips them.
- 58-60: the host side, C programs (they run under c2 itself, which offers its own API to the programs it
  runs): one that compiles a script, lists its functions, stops it at a breakpoint and reads its
  variables, survives its crash, and gets its errors as records; a hot reload whose `[[persist]]` globals
  carry over, a struct gaining a field; a sandboxed mod that can't touch files or end the host.
- 61: `c2 -C`, a C² program as plain C for any other compiler.
- 62: unit tests with `runtime/unittest`: `suite()`, `test()`, `test_eq()`, a count per suite and an exit
  code for `make`.

`c2 tour/demo_16_overloaded_functions.c2` runs one.  `make test` runs them all (suite `c2-tour`), so
they keep working; `make tour` runs them one after another.  `python3 sort.py` (from `tour/`) renumbers
the files 01, 02... in their current order (add one as, say, `demo_40a_x.c2` to land between 40 and 41, then run it).

Walk through all of them, each file shown and then run (from `tour\`):

    if exist ..\c2.exe for %i in (demo_*) do type %i && ..\c2 %i && pause

(In a `.bat` file, write `%%i`.)  On Linux and macOS: `for f in demo_*; do cat $f; ../c2 $f; read; done`
