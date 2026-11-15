# tests/libm: how runtime/libm.c2 was made, and checked

`runtime/libm.c2` is C²'s own math library: the functions `c2 -det` (`C2_set_deterministic`) gives a
program, the same bits on every machine.  It uses only `+ - * /` and `sqrt`, each rounded once.

- `gen.py` prints the tables and constants (2^(j/128), log(1/c), 2/pi's bits, atan(i/32), pi/2 in parts)
  from 110-digit `decimal` arithmetic: `python3 gen.py`.
- `fit.py` fits the polynomials of erfc, Gamma and lgamma (Chebyshev, against 60-digit references):
  `python3 fit.py G` (erfc), `gamma`, `lgamma`.  The output was pasted into libm.c2.
- `check.py` measures the error of each function in ulps against 60-digit references, on random
  arguments; `edge.py` compares special arguments (0, -0, inf, nan, the edges of the ranges) with the C
  library's.  Both run `dump`, built from dump.c:

      cc -O2 -fno-builtin -std=c2x -Dweak=maybe_unused -o dump dump.c -lm
      python3 check.py            # or: python3 check.py sin pow
      python3 edge.py

`tests/c2/libm_det.c` is the test that matters day to day: a hash of thousands of results, which must
be the same on every platform, in every mode (JIT, interpreter, `c2 -C` with gcc, clang or cl).
