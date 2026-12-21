# rcc's tests

From [dstogov/rcc](https://github.com/dstogov/rcc) (Dmitry Stogov's Rational C Compiler; `tests/rcc/` of its
branch `draft`, at b4903ca, MIT license: LICENSE), thank you.  Its `NAME.test` files hold the program and what rcc prints: the program
is here as `NAME.c`, unedited.  `NAME.expect` / `NAME.expectrc`: what it prints and returns; `NAME.expecterr`:
rcc rejects it, and so must c2, on that line (the messages' words are each compiler's own).  `NAME.files`:
`inc/main.c` (ours), for those without a `main()`.  `NAME.skip`: not run, and why (what c2 doesn't do yet).
