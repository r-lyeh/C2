Third-party code compiled into C².

minicoro by Eduardo Bart (minicoro.h, v0.2.0): https://github.com/edubart/minicoro, public domain or
MIT No Attribution (see its end).  Coroutines for rt/coro.c2; c2.c includes it with MINICORO_IMPL.

stb_sprintf by Jeff Roberts and Sean Barrett (stb_sprintf.h, v1.10): https://github.com/nothings/stb_sprintf,
public domain or MIT (see its end), vendored at commit d9d1bb37d2ea313eb8a734452b178b2c27bbb951
(Nov/2026).  The printf family of programs; c2.c includes it with STB_SPRINTF_IMPLEMENTATION and
STB_SPRINTF_STATIC, unless C2_NO_STB_SPRINTF is defined.  Two local changes, marked `C²:`: printing
INT_MIN / LLONG_MIN negated a signed value (undefined behaviour, which gcc -O2 miscompiles), it negates
the unsigned value instead; and infinities and NaNs print as C's printf does (`inf`, `nan`, `INF` and
`NAN` for %E and %G; stb wrote `Inf`, `NaN`), a NaN without its sign (x86 makes -nan, ARM nan).

MIR by Vladimir Makarov, MIT license (see LICENSE): https://github.com/vnmakarov/mir

Vendored at commit 61e3b7e1dfdf2126877f08585eb39cb7a295c931 (Dec/2026): only the files C²
compiles (mir.c and mir-gen.c, plus the headers and per-target files they #include).  c2mir,
the tools and the tests are left out.  To update, copy the same files from a newer checkout.

Local changes, marked `C²:` / `c2:` in the code: mir.c and mir-gen.c start with build guards (NDEBUG,
gcc's no-tree-sra, a signed char); mir.c's scanner refuses only an overflowing constant, not a subnormal
one (`9.9999461e-41f`; upstream since Dec/2026 refused it); and square roots, `fsqrt` / `dsqrt` (mir.h,
mir.c, mir-interp.c, and every target's patterns; c2 emits them on x86-64 and aarch64, where they've run).
Both as patches for upstream, with tests: mir-patches/ (see PR.md).  Keep them when updating unless upstream has
the fix.  (The Windows lazy-generation stub and Apple's `va_start`, ours before, are upstream now.)  All of them, and what was sent upstream: PR.md.
