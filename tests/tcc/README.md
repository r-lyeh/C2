# TinyCC's tests

From [TinyCC](https://repo.or.cz/tinycc.git) (`tests/tests2/`), by Fabrice Bellard and TinyCC's contributors, some of
them from [picoc](https://github.com/jpoirier/picoc) by Zik Saleeba; as kept by Dmitry Stogov in
[dstogov/rcc](https://github.com/dstogov/rcc) (`tests/tinycc/tests2/` of its branch `draft`, at b4903ca), thank you all.  License:
LGPL 2.1 (COPYING), picoc's part BSD (LICENSE).  They're only read by c2's test runner: no part of c2.

The programs are unedited.  `NAME.expect` / `NAME.expectrc`: what TinyCC's prints and returns; `NAME.expecterr`: it doesn't
compile, and c2 must say so on that line; `NAME.skip`: not run, and why (what c2 doesn't do yet).
