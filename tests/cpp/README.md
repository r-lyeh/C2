# Preprocessor tests

Each `NAME.c` is run through `c2 -E`, and its text compared with `NAME.expect`, spaces aside; `NAME.expecterr`:
the error it must give; `NAME.skip`: not run, and why.  All as kept by Dmitry Stogov in
[dstogov/rcc](https://github.com/dstogov/rcc) (branch `draft`, at b4903ca), unedited, thank you:

- `NAME.c`: rcc's own (`tests/cpp/`), MIT license: LICENSE.
- `paul-NN.c`: from Paul Mensonides' message "How macro expansion works" (`tests/cpp-paul/`).
- `tcc-NN.c`: [TinyCC](https://repo.or.cz/tinycc.git)'s `tests/pp/`, by Fabrice Bellard and TinyCC's contributors, LGPL 2.1:
  COPYING.tcc.  Only read by c2's test runner: no part of c2.
