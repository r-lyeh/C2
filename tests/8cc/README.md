# 8cc's tests

From [rui314/8cc](https://github.com/rui314/8cc) (`test/`, MIT license: LICENSE), unedited.  Each test
defines `testmain()` and checks itself with `expect(...)`; `inc/testmain.c` (8cc's `test/testmain.c`) is
the program's other file (`NAME.files`).  What GCC printed and returned on Linux is `NAME.expect` /
`NAME.expectrc`.  Not run, each with a `NAME.skip` saying why: GCC extensions c2 doesn't take (`$` in
names, `sizeof(void)`, zero-size structs, excess initializers), implicit int, x87's long double, Linux's
own macros.  `NAME.skip-windows`: output that depends on `long` being 64-bit, or on `wchar_t`'s size.
