## Ideas
What's left to do, by priority.  Finished work is in CHANGELOG.md (an idea that's done leaves this file).
Effort is a rough guess at the size of the change in `c2.h` (S: < 100 lines, M: a few hundred, L: a large
change or a design question first).

### 1. Next
Planned for 1.0.2: generics and allocators (the two below).
- **Iteration, the rest**: Unicode's rule GB9c (Indic conjuncts, Unicode 15.1: its `InCB` property isn't
  in the tables yet).
- **Generics with `T` and `S`** (L, 1.0.2) *(MR)*: `T add(T one, T two) { return one + two; }` makes a version
  per argument types, as C++ templates; `S` a second type.  To settle: reserved only where not declared,
  or always in .c2; calls where T can't be deduced (`zero(int)()`); mixed int/double arguments; generic
  structs (`pair(int, string)`); overloads with a generic version; where versions live (`add__int` in
  `-C` output).  Today's nearest: macros with `typeof`, and `array(T)`, `map(K, V)`, `set(K)`.
- **Hot reload, the rest** (M): `[[persist]]` without the runtime's reflection (the compiler could emit
  the tables for persisted types alone), so plain `.c` files can persist; stable function addresses
  across reloads (a jump table the host keeps); keeping the previous program alive until suspended
  coroutines finish, instead of refusing the reload.  Reload cost: each compile with the runtime takes
  ~60 ms on Linux (it was ~0.2 s) and several times that on Windows (see Start-up).
- **Start-up, the rest** (M): a hello world takes ~35 ms on Linux (1.0.0: ~42 ms on the same machine;
  Dec/2026: a module's functions compiled only when used, then ~30% fewer instructions: the
  preprocessor's tokens, attributes, the register table cleared).  Tried and dropped: keeping each token read for the parser's second read
  (a lookup costs about what reading the token again does).  Most of the rest: preprocessing the
  runtime, and the prescan's pass.  Next: an on-disk cache of the declarations keyed by a hash of source
  and options (MIR's `MIR_write` / `MIR_read` for the bodies).
- **Allocators, the rest** (M, 1.0.2) *(MR)*: runtime/heap.c2 has the core (Dec/2026): `allocator`, one
  plain C function `void *a(void *p, size_t size, size_t opts)` (opts: alignment | `ALLOC_FLAG_*`;
  sizes from the top are queries, `ALLOC_CONTEXT` ... `ALLOC_ALL_THREAD_STATS`); the stack
  (`allocator_push`/`pop`/`top`, `heap` at the bottom: the C library's malloc, no header, so C code can
  free its blocks); `allocator_new(fn, ud, name)` (64 slots, each a real C function: C and FFI callers
  get a plain pointer); the word in front of each block (`p[-1]`: 48 random bits of this run, a 10-bit
  generation, a 6-bit slot; the size at `p[-2]`), so `free`/`realloc` find the owner and never mistake a
  C library block; arenas (known by address, so a block freed after `arena_reset` is harmless;
  `0xDD` over a reset without `NDEBUG`); a container's own (`[[allocator(a)]]`, what it holds copied
  into it) and a module's (`#import "x" [[allocator(a)]]`); the stale-container stop; `__on_oom`;
  `debug_allocator`; `tlsf_allocator` (zloc); `C2_set_allocator`.  Still to do:
  - reads of a stale container (`xs[0]`, `count()`) aren't checked, only what adds or grows.
  - a module's allocator around its global initializers (they run before the binding) and through
    `throw` out of the module (its depth count is left one up).
  - per thread: the stack and the counters are one copy today (C² programs run one thread).
  - the built-in allocators placing the word in the 8 bytes before the block, not in a 16-byte pad
    (8 bytes a block); the C library's usable size (`malloc_usable_size`, `_msize`, `malloc_size`).
- **Fuzzing, the rest** (S): CI runs Csmith weekly (.github/workflows/ci.yml); YARPGen there too, and
  C-Reduce on what it finds.
- **Eval, the rest** (S-M): a call's arguments as expressions (`heal(hero, level * 2)`: today a global, a
  part of one or a literal), locals of a paused frame (the debugger's `C2_local`), `?:`, and `+=`.
- **Crash containment, the rest**: a cheaper `C2_set_debug` (one store per call, the line from the
  return address: ~1.8x today on numeric loops); the Windows path of `C2_guard` run on Windows.
- **Safe mode** (L): bounds-checked pointers and arrays, null checks, overflow and shift traps,
  inserted by the compiler (2-3x slower).  Start with the cheap ones (null, division, array indexes with
  a known length, `array(T)` indexes against their count).
- **More save formats** (M each) *(MR)*: INI (sections are the top struct's fields), CSV (an array of
  structs, a row each), msgpack (a transport).  Each a writer and a reader over the same tables and the
  `runtime/doc` tree.
- **Overloading, the rest**: interfaces
  (`typedef { load, save } I;`); sets whose receivers all differ still pick
  by the first argument alone (`f(int, double)` and `f(double, int)`: `f(1, 2)` is the first).
- **Sandbox, the rest** (S-M).  `C2_sandbox(c2, 1)` / `c2 -sandbox` is done.  Next:
  - **`C2_sandbox_dir(c2, "saves/")`** *(MR)*: a folder sandboxed scripts may write in.  `fopen` for
    writing, `remove`, `rename` (both ends) and `mkdir` allowed for paths inside it, refused elsewhere.  A
    path is made absolute against the folder, `.` and `..` resolved, refused if it leaves the folder;
    links resolved before the check (`realpath` / `GetFinalPathNameByHandle`).  Several folders: call it
    again.  Saves (`x.save(path)`, `path.tmp` + rename) then work in the sandbox, in that folder only;
  - `assert()` failures unwind to the host as `abort()` does;
  - `-C` output: a sandboxed `c2_rt()` (a flag in the generated `c2_init`);
  - sockets and the network: refused already (outside C²'s table); say so in the docs;
  - reading: limit `fopen` for reading to folders as well, if mods should not read the player's files.
  It stays a guard against mistakes; for hostile code the answer is a separate process.
- **From Replay's feedback** (feedback.md, Nov/2026).  Done: crash containment (`C2_guard`), an arena per
  program, determinism (`-det`), debug hooks, function lists, diagnostics.  Open:
  - **A real sandbox** (L): safe mode + a capped arena + an instruction/time budget (a counter on loop
    back-edges and calls, like Lua's count hook).
  - **Faster code** (L): MIR is about half of `gcc -O2` on some code (ed25519: 12 ms vs 6).  Inlining
    small functions in C² itself (before MIR) is the cheapest lever.
  - **Ahead of time (`c2 -C`)** (S): say in the output's header that `c2_rt.c` needs `-std=c11`
    (`timespec_get`) and coroutines `minicoro.h` on the include path; run the tour both ways in `make test`.
  - **WASM** (M): `-C` output through emscripten, plus minicoro's WASM backend; a demo settles it.
  - **A versioned specification** (M): what each `__C2__` version promises (the book as the spec), and
    maybe `#pragma c2 202611`.
  - **A parse API** (L): the syntax tree with positions (C² compiles in one pass: a second representation).
  - **Editor support** (M-L): a header for clangd spelling the extensions as macros, then a language
    server (diagnostics first).
- **A debugger, the rest**: hooks, breakpoints, frames and locals are done (`C2_set_hook`...).  Open:
  watch expressions (Eval, above); the Debug Adapter Protocol from the host (a small server in c2.h), so
  VS Code or Visual Studio show breakpoints, variables and the stack; native JIT frames for gdb would
  need MIR to emit DWARF/PDB (not soon; `c2 -C` output with `#line` already works in gdb).
- **[[math(fast)]]** (M): faster math functions where there are (SIMD over arrays, approximations with a
  stated error, the CPU's instructions); today it warns and uses the C library's.
- **The runtime inside c2**: one file to ship, the runtime always matching the compiler.  A generated
  `runtime_embed.c` (each `runtime/*.c2` as a string, ~130 KB, committed so `cl c2.c` keeps working); a
  `runtime/` folder on disk wins, else the built-in copy; messages name `<runtime>/string.c2:42`;
  `c2 -runtime-dump dir/`; `C2_runtime_dir(c2, "data/rt")`, `C2_add_module(c2, name, text)`.
- **Reflection, the rest**: loading's messages name the variable (`hero.hp: ...`, needs the argument's
  text in the `any`); a module's exported functions in `functions()`; the host calling by name
  (`C2_eval`); variadic functions; `[[clamp]]` on a global.
- **The benchmarks table**: CI runs tests/bench.py weekly on Linux; the README's table (Windows) is still
  refreshed by hand.
- **Closures** (L) *(MR)*: nested functions that use the enclosing function's variables; `try { }
  catch` blocks *(MR)*, `foreach` bodies as functions, callbacks without `void *arg`, `co_create({
  ... })` would build on it.  The question is lifetime: captures that outlive the frame go to the heap.
  Captures through plain C function pointers need a hidden struct or trampolines.
- **Outside C test suites** (M each) *(MR)*, each a `tests/<name>/` suite with a `.skip` per test we
  can't run: [c-testsuite](https://github.com/c-testsuite/c-testsuite) (single-file tests, easiest
  first); [gcc's torture tests](https://gcc.gnu.org/onlinedocs/gccint/C-Tests.html) (GPL: fetched, not
  vendored; GNU extensions skipped by the hundred);
  [llvm-test-suite](https://github.com/llvm/llvm-test-suite) `SingleSource/`;
  [Fujitsu's](https://github.com/fujitsu/compiler-test-suite) `C/`;
  [CompCert-small-tests](https://github.com/AbsInt/CompCert-small-tests) (`abi/`: compare with c2-abi).

- **`[attr]`, a shorter `[[attr]]`** (S) *(MR)*: in `.c2` files only.  `[free] void buf_free(buf *b)`,
  `int hp [clamp(0, 100)];`.  The catch: `[` is also an array's size and a subscript, so the short form
  goes only where an array can't be: before a declaration's type, after a function's `)`, and after a
  declarator only when the brackets hold an attribute's name (`[clamp(...)]`, `[skip]`: a known
  attribute, or `name(` / a name that isn't a constant in scope); `int a[N]` stays an array, and
  `[[...]]` always works.  To decide: whether an unknown name in `[x]` after a declarator is an error or
  an array size.  Doubtful *(MR)*: attributes also go after a declarator, before the `;`, so
  `int a[2][hp];` reads as an attribute, or as a second dimension once a `constexpr int hp` is
  declared some lines above, and the meaning changes with no error.  Probably not worth it as it is.
- **Shaders: C² to SPIR-V** (L) *(MR)*: structs, functions and `main()`s of a `.c` (or `.c2`) file as GPU
  code.  Not from MIR: SPIR-V wants structured control flow (`if`, loops; MIR has jumps), typed values
  and pointers (MIR keeps memory as bytes and 64-bit integers), no recursion and no function pointers.
  Design:
  - **A typed IR of its own**, from the parser's tree (today the parser emits MIR as it reads): the
    functions as typed expressions and structured statements, kept whole, so they can be optimized
    before any code is written: constants folded, functions inlined (a shader has no calls worth
    keeping), dead code and unused resources removed, common subexpressions shared, loops with known
    counts unrolled, vector operations kept as vectors.  SPIR-V (and GLSL / HLSL text) is written from
    that, and the same IR could later feed MIR too.
  - **A shader profile** of the language: vector and matrix types with their operators and swizzles,
    `[[vertex]]` / `[[fragment]]` / `[[compute(8, 8, 1)]]` entry points, `[[binding(0)]]` resources,
    `[[location(0)]]` inputs and outputs, and an error for what a GPU can't do (recursion, function
    pointers, `malloc`, strings).
  - **Steps:** GLSL / HLSL text first (readable; glslang / dxc make the SPIR-V and check it), then SPIR-V
    itself, validated with `spirv-val`.
  - The same file runs on the CPU too (the JIT): a shader debugged with `printf`, tested by the suite.

### 3. Postponed
- **ARM64, the rest**: Windows on ARM64's struct ABI is still the x64 one in c2.h (HFAs not done);
  on Apple, a C host calling a script with more than 8 integer (or float) arguments: Apple packs
  the ones on the stack by their size (an int in 4 bytes), MIR gives each 8.
- **Calls over many values, the declared forms** (S-M) *(MR)*.  Done: `f(a, b, c ... x)` at the call
  site.  Designed, not built:
  - **`free(a, b, c)`** by the compiler: one free per argument by its type (`[[destructor]]` →
    `T_free(&a)`, containers → their free, a plain pointer → `free(p)`), each set to NULL after; a
    temporary or something that owns nothing is an error.  Fixes C's `free()` on an `array(T)` crashing.
  - **`print(...)` / `prints(...)`**: each argument printed by its type (numbers and text directly,
    structs, enums and containers through reflection); no newline added; `fprint(stream, ...)`.
  - **The group anywhere, `[a, b ...]`** *(MR)*: `printf("%s\n", ["hello", "world" ...])`, `a.push([1, 2,
    3 ...])`.  Today the group must come first (`f(a, b ... x)`); this is the same thing with its edges
    marked, and `f(a, b ... x)` stays as the shorthand for a leading group.  The `...` inside says it is
    a group of arguments, not a value: each element still picks its own overload (`["x", 1, 2.5 ...]`),
    which no array could hold.  Better than `[1, 2, 3]` alone (reads as an array: `push([1, 2, 3])` on an
    `array(array(int))`, `printf` silently called twice) and than `[1, 2, 3]...` (a list made then
    spread).  To settle: `[x ...]` with one element is an error (it reads as GNU's range `[0 ... 9]`,
    which stays free for ranges later); one group per call (two: zip or product?); `f([[...` lexes as
    an attribute.  It keeps `[ ]` for **array literals** (`array(int) a = [1, 2, 3];`, `test_eq(v,
    [1, 2, 3])`; `{1, 2, 3}` is an error today), and spreading an array variable at run time
    (`b.push(xs...)`: one type, a loop) is a separate idea, after those.
- **Operators, the rest**: `[[operator=]]` as another
  spelling of `[[copy]]` *(MR)*: same signature and meaning, but `[[copy]]` also runs where no `=` is
  written, so the name should say it is the copy.
- **`C2_load`, the rest**: headers needing more compiler extensions (inline asm, `__builtin_*`, MSVC
  intrinsics), `long` in MSVC-built libraries (32-bit there: a per-library size and a warning), and
  scoping a plain `.h`'s macros (`windows.h`).
- **Coroutines, the rest**: values through `co_yield(v)` / `co_resume` (minicoro's push/pop storage).
- **`[[pure]]`, the rest** (S-M): writes through a pointer parameter, calls through function pointers;
  then use it: the same pure call twice computed once, hoisted out of loops, `__attribute__((pure))` in
  `-C` output.
- **Native executables and DLLs** (M with libtcc compiling the `-C` output in-process); other back ends:
  QBE, Cranelift, LLVM (each a large dependency).
- **Modules, the rest**: methods for private types, `__m3_x` showing in some messages.
- **Several files, the rest** (M): truly separate compilation (a unit's types and macros can still meet
  another's: one translation unit underneath); a literate file's ```` ```c ```` and ```` ```c2 ````
  blocks as two files of one program.
- **API polish**: `C2_undef` / `C2_reset_options`, a `C2_run_main` that tells "no main" from a result of
  -1, diagnostics through a callback.

### 4. From the reviews, not picked yet
- **More tests** (postponed): one test per pair of features used together; a fuzzer feeding arbitrary
  bytes to `C2_compile` under ASan (a game compiles text it didn't write).  (Csmith/YARPGen: tests/fuzz.py.)
- **Docs**: say near the top of the README that C² is not a security sandbox; a short limitations box
  (64-bit only, one translation unit, built-in headers, `long` is 64-bit); `C2_load`'s `header` is a
  path.
- **Prelude names**: the always-included headers declare names games use (`y0 y1 j0 j1 jn yn`, `gamma`,
  `index`, `time`...): drop the obscure ones from the `.c2` prelude, and let a file-scope definition
  shadow a prelude declaration the file never uses; a test for `struct stat` and `stat()`.
### 5. Decided against, or on hold
- **Dropping the long type spellings** (`int8` ... `uint64`, `flt32`, `flt64`), Dec/2026 *(MR)*: they
  stay beside `i8` ... `f64`; `int32` reads better than `i32` to many programmers.
- **`[[packed]] struct x {};`** (S), on hold: unaligned atomics and some vector instructions fault on
  ARM64, and packed structs by value must match clang on each ABI.  Test on macOS/ARM64 first.
- **`a["b"]` as `a.b`** (M) for constant strings; with a run-time string it is reflection.
- **Local macros scoped to a loop or a function** (L for little gain): file-scoped macros in `.h2`
  give most of the benefit.
- **A Lua-like API** (M-L).
- **`[[operator=]]` from another type** (`s = "hi"`): implicit conversions on assignment are where
  surprises come from; `s.assign("hi")` stays.
- **`0.0d`, `0u`-style untyped literals**: C converts already; new suffixes make code less portable.
- **Tail calls to other functions**: a new MIR instruction in every back end.
- **MIR as a DLL**: smaller `c2.exe` but one more file, no stable ABI between MIR versions, no help on
  iOS/consoles, no effect on script speed.
