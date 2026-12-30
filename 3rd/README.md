Third-party code compiled into C².

minicoro by Eduardo Bart (minicoro.h, v0.2.0): https://github.com/edubart/minicoro, public domain or
MIT No Attribution (see its end).  Coroutines for rt/coro.c2; c2.c includes it with MINICORO_IMPL.

stb_sprintf by Jeff Roberts (stb_sprintf.h, v2.00): https://github.com/nothings/stb_sprintf,
public domain or MIT (see its end), vendored at commit 6fec4c3 (Dec/2026).  The printf family of
programs; c2.c includes it with STB_SPRINTF_IMPLEMENTATION and STB_SPRINTF_STATIC, unless
C2_NO_STB_SPRINTF is defined.  One local change, marked `C²:`: a NaN prints without its sign (x86
makes -nan, ARM nan).

rpmalloc by Mattias Jansson, MIT license (rpmalloc/LICENSE): https://github.com/mjansson/rpmalloc,
vendored at commit f4a67d8 (Dec/2026), rpmalloc.c and rpmalloc.h.  The malloc of `c2 -rpmalloc`; optional:
c2-rpmalloc.c includes it, and only a build with C2_RPMALLOC has it.  Two local changes, marked `c2:`:
<stdatomic.h> is left out where c2-rpmalloc.c has C11's atomics for MSVC, and so is malloc.c.

MIR by Vladimir Makarov, MIT license (see LICENSE): https://github.com/vnmakarov/mir

Vendored at commit 61e3b7e1dfdf2126877f08585eb39cb7a295c931 (Dec/2026): only the files C²
compiles (mir.c and mir-gen.c, plus the headers and per-target files they #include).  c2mir,
the tools and the tests are left out.  To update, copy the same files from a newer checkout.

Local changes, marked `C²:` / `c2:` in the code: mir.c and mir-gen.c start with build guards (NDEBUG,
gcc's no-tree-sra, a signed char); mir.c's scanner refuses only an overflowing constant, not a subnormal
one (`9.9999461e-41f`; upstream since Dec/2026 refused it); and square roots, `fsqrt` / `dsqrt` (mir.h,
mir.c, mir-interp.c, and every target's patterns; c2 emits them on x86-64 and aarch64, where they've run).
mir-gen.c's loop-invariant pass moves only the loop's own instructions, its value numbering tells a call's two
results apart once copied, and leaves `r = phi (r)` and `r = ext (r)` alone, mir-gen-x86_64.c passes a struct of up to 64 bytes by moves, not memcpy, and touches each page of a stack that grows on
Windows, mir-gen-aarch64.c takes more than 4095 bytes of arguments, its lazy generator works for one thread at a time (any may call; mir-x86_64.c writes a thunk's jump at once), mir-x86_64.c's interpreter
shim keeps floating point arguments on Windows, and its dead-code passes keep
volatile accesses.  The live analysis (mir-gen.c, mir-bitmap.h) leaves out of its sets the vars that never leave their block;
register allocation and dead store elimination keep theirs by blocks of points and groups of locations.
And `align_log2` of a `MIR_item`: its
data starts at a multiple of 1 << it.  And mir.c's `_MIR_new_worker`: contexts that generate functions of one on several threads.  And the
stub of a function made on its first call reaches its end when that's over 2 GB away (mir-x86_64.c; 128 MB, mir-aarch64.c).
As patches for upstream, with tests (not the volatile one): mir-patches/ (see PR.md).  Keep them when updating unless upstream has
the fix.  (The Windows lazy-generation stub and Apple's `va_start`, ours before, are upstream now.)  All of them, and what was sent upstream: PR.md.
