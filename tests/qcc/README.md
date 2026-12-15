# qcc's tests

From [maekawatoshiki/qcc](https://github.com/maekawatoshiki/qcc) (`test/` and `example/`, MIT license:
LICENSE), unedited.  The `test/` ones define `test()`, 0 when it passed: `inc/qcc_main.c` calls it (qcc's
own `test/main.c` prints in colour and needs `-DTEST_NAME`).  `example/` ones are `example-NAME.c`; those
reading input or the clock aren't here.  What GCC printed and returned on Linux is `NAME.expect` /
`NAME.expectrc`; `NAME.skip`, `NAME.skip-interp`: not run (there), and why.
