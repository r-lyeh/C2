## Ideas
What's left to do, by priority.  Finished work is in CHANGELOG.md (an idea that's done leaves this file).
Effort is a rough guess at the size of the change in `c2.h` (S: < 100 lines, M: a few hundred, L: a large
change or a design question first).

### 1. Next
Planned for 1.0.3 *(MR)*: the rebuild.  The language and the API stay as they are (every test passes at each
step); the machinery underneath changes.  In this order (done Dec/2026: step 1, the compile's state in structs cleared per
compile, its memory in reused chunks; step 2, a tuple's list read directly, the full syntax tree postponed;
step 4: the runtime on demand, its snapshot's first half, deferred bodies skipped in the text; names' cost;
threads; the self-test at build time; tests of the code's shape; now: our own IR):
- **Our own small IR between the tree and MIR** (L): destroying locals and running defers on the ways out
  as one pass (today spread through statement emission: the shared and chained unwind pieces); dropping
  repeated stale-container checks (`__c2_cread_`); copy propagation; inlining small functions and loop work
  MIR doesn't do (bench: fib 0.32x, sieve 0.48x, nbody 0.49x of cc -O2).  Dec/2026, measured: MIR
  already inlines direct calls of up to 50 instructions (a small `add` in a loop: no cost); its
  `inline` call (up to 200) made a call-heavy loop slower (1.53 to 1.90 s), and gcc ran it in 0.21 s.
  The machine code of sieve and fib is close to the MIR given (fib's one call goes through a thunk);
  what's missing is what MIR doesn't do: loop-invariant code motion (matrix: `m1[i]` and the
  `ext32` of `i` and `j` again each time round the inner loop), keeping a global's address out of a
  loop (hoisting it to the function's entry: sieve 4% faster, nbody 13% slower, so only a loop's
  preheader will do), real inlining.  Those want the IR: its loops, not single-pass text.
  Begun Dec/2026: (1) the IR: a function's code is kept (IrIns: code and operands, labels, text mode's
  locals) and goes out to MIR at its end (`ir_flush`), the same either way (`-S` unchanged, compile ~1%
  more instructions); (2) its first pass, `ir_licm`: loops found from c2's rotated shape (a label, the
  last branch back to it, nothing outside jumping in), what's invariant and worth a register (loads,
  multiplies, conversions, floating point, and what they need) moved before it once (matrix 0.57x to
  0.72x, heapsort 0.94x to 1.04x; total 0.79x to 0.82x); (3) copy propagation, `ir_copyprop`
  (shorter MIR, the same speed: MIR's allocator had joined most copies).  Looked at and not worth it
  now: a pass for repeated stale checks (`__c2_cread_`: indexing has none, a for's condition and a
  for-each have one each already; they're left at method calls), common subexpressions in a block
  (MIR's CSE does them: matrix's two `ext32 k` are one `movslq`).  What's left of the gap is MIR's
  back end: fib's call through a thunk, sieve's byte loop (gcc unrolls and widens it), nbody's
  floating point.  Then (4) common subexpressions in a block, (5) dead code, (6) innermost loops'
  int counters kept 64-bit (matrix 0.72x to 0.85x; the 16 benchmarks 0.83x); (7) small innermost
  loops unrolled four times (sieve 0.49x to 0.59x); (8) a recursive function's self call compiled into
  it, three levels (fib 0.35x to 0.52x; two levels were slower than one: MIR's allocation); (9) loads
  kept across stores into other globals (nbody 2%).  What's left of the gap is MIR's own: nbody and
  particles call `sqrt` (MIR has no square-root instruction: a call, with every xmm register saved around
  it; gcc: one `sqrtsd`), fib and method-call pay for calls (MIR's go through a thunk), sieve's stores
  through a constant address (`movabs` each time).  Done since: MIR's `dsqrt` / `fsqrt` (nbody 0.55x
  to 0.83x).  The other targets have them too, and the pull request is ready (3rd/mir-patches/).  Next here: (f)
  the ways out (destructors, defers) compiled once each and shared by every exit, in the IR (today a
  defer is compiled again at each exit; a function's code size and compile time, not its speed: (L),
  each exit kind needs its own end of the chain); (g) the stale checks need facts along paths
  (`a` not null here) the IR doesn't keep yet: not worth it alone.  A temporary written twice (?:'s result) or a
  named variable never moves now: the pass has no dataflow yet, only "written once in the function".
- **The runtime compiled once** (M): runtime/*.c2 are compiled again on every run (runtime_2611's largest
  functions are serial.c2's `call_text`, `ev_primary`, `load`).  Cache it per runtime version, or generate a
  function only when first called by default.  Dec/2026: heap.c2's allocator slots' functions compiled
  only for programs that make allocators (hello world 250M to 220M instructions); then the runtime on
  demand (`C2_runtime(c2, 2)`, the c2 tool's: map, reflect, hash, intern, doc, serial read only when used;
  220M to 96M, 46 ms to 16 ms); then the snapshot's first half: the runtime's preprocessing and pre-scan
  kept, later compiles in the process start from a copy (a host's later compiles ~27% fewer
  instructions).  Next: (a) the self-test at build time (below); (b) per thread, once the state is
  `C2_TLS`: a snapshot each thread, or one shared read-only (it is: compiles copy what they change);
  (c) the second half, the parse.  Dec/2026, measured: of a host's later compile (~150M), the
  runtime's declarations are ~15M (after the bodies' skip in the text: ~12M a compile less), the
  runtime's functions the program reaches (define_wanted) ~37M, MIR_link ~13M.  Keeping the
  declarations: ~10%, and they make MIR items (prototypes, globals' data) in each compile's own MIR
  context, to be made again from what's kept, and depend on the program for weak functions, hooks
  and overloads: (L) for 10%, not now.  The functions: each compile generates the same ~55 again (a
  hello world's, for a host: the heap, maps, reflect_global), but their code depends on the program
  (throws, overloads, counters' names): MIR's side, last.
- **Names interned** (M): each identifier once, lookups by pointer; no linear scans (Dec/2026: `tfn_find`
  was one, 4.4M `strcmp` in one compile).  Dec/2026, measured first: the lexer's keywords and attribute
  words, and `snprintf("%s")` name copies, were most of it: fixed without interning (-9% a host's
  compile, -12% hello world).  Left: compares ~3% (find_var, module_decl_name, name_is_item,
  prescan_addr_taken), formats ~3%: pointer interning (Token, Var, Func names) would save about half
  of that, touching most of the front end; not now.  The lexer itself is the bigger cost (12%, and
  each token read again by peeks and look-aheads).
- **Tests of the shape of the code**: done Dec/2026 (`// shape:` lines, tests/test.py's check_shape).  More
  forms when needed: a loop's instructions alone, "no stale check inside this loop".
- **Compiling on several threads**: done Dec/2026 (see the changelog).  The rest: a crash's report
  finds the functions of the thread's last compile (a program compiled on one thread that crashes on
  another names no function: a process-wide table of every live program's code, under a lock); the
  coroutines' stack size is the thread's last compile's (an interpreter-compiled program's coroutines
  run on another thread with 1 MB, not 8); MIR's interpreter and generator write the same constants
  into their tables at each context's start (ThreadSanitizer sees it; harmless).
- **Iteration, the rest**: Unicode's rule GB9c (Indic conjuncts, Unicode 15.1: its `InCB` property isn't
  in the tables yet).
- **Hot reload, the rest** (M): `[[persist]]` without the runtime's reflection (the compiler could emit
  the tables for persisted types alone), so plain `.c` files can persist; stable function addresses
  across reloads (a jump table the host keeps); keeping the previous program alive until suspended
  coroutines finish, instead of refusing the reload.  Reload cost: each compile with the runtime takes
  ~60 ms on Linux (it was ~0.2 s) and several times that on Windows (see Start-up).
- **Start-up, the rest** (M): a hello world takes ~35 ms on Linux (1.0.0: ~42 ms on the same machine;
  Dec/2026: a module's functions compiled only when used, then ~30% fewer instructions: the
  preprocessor's tokens, attributes, the register table cleared).  Tried and dropped: keeping each token read for the parser's second read
  (a lookup costs about what reading the token again does).  Dec/2026: each file's tokens kept for the
  process (~10% off every compile after the first).  Most of the rest: parsing the runtime, and the
  prescan's pass; the way past it is the snapshot under Postponed.
- **The self-test at build time**: done Dec/2026 (MIR's files check their own build; see the changelog).
  Rejected on the way: c2.h including MIR (one file to build): mir.c and mir-gen.c can't share a
  translation unit (the same VARR types, target tables, and macros over each other's fields) without
  a patch kept over MIR's own sources.
- **Fuzzing, the rest** (S): CI runs Csmith weekly (.github/workflows/ci.yml); YARPGen there too, and
  C-Reduce on what it finds.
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

- **Readable `c2 -C` output** (M for A, XL for B) *(MR)*, an idea, not decided (Dec/2026: MIR's C is
  fine for now).  Today's C is MIR's shape: every variable an `int64_t` register (`r_s`, `r__t1`),
  memory through casts (`*(c2_m_i64 *)(intptr_t)(r_p)`), strings and globals as byte unions, `goto`s for
  every `if` and loop, an expression split into one-use temporaries, the whole runtime in front.  Emitting
  C from C²'s own IR instead of MIR alone changes little: the IR has the same shape (the parser lowers
  control flow as it reads).  (A) Clean up the C backend, a step at a time: C types and names for
  variables (carried into the IR), strings as `"..."` and globals as their types, one-use temporaries
  folded back into expressions (copy propagation finds them), c2's fixed loop shape turned back into
  `while`/`for` and `if`, only the runtime the program uses.  Readable C99 for the program's own
  functions, still correct by construction (the same code that runs); C² still shows lowered (`Vec_len2(a)`,
  a `defer` at each exit).  (B) A C²-to-C transpiler keeping `for (x : xs)`, `defer`, methods, f-strings
  as idiomatic C: needs a syntax tree (see `C2_get_AST()` below: they'd share it) or a second emitter in
  every parser function, and a C rendering of every feature kept in step with the compiler for good.
  Which depends on what -C is for: portability and debugging (A is plenty), or leaving C² / handing C to
  others (only B).  How -C does today (Dec/2026, the 16 benchmarks, its C built with gcc -O2): c2 -C takes ~10 ms, gcc
  0.2-0.3 s on its 20-120 KB; the program runs at 0.84x of gcc on the original source (c2's JIT: 0.86x),
  0.92x without heapsort, which is 2x slower at gcc -O2 (12.2 s; -O3: 5.8 s, faster than gcc's own 6.6:
  the goto-shaped branches aren't if-converted at -O2).  What costs it: every load and store `may_alias`
  (gcc can't keep a value in a register across a store), every library call through a pointer looked up
  by name (`c2_rt("sqrt")`: nbody's sqrt can't become sqrtsd; 0.79x), C²'s own unrolling and recursion
  copies (fib 0.64 s from c2 -O0's C, 0.76 from -O2's).  C²'s passes help it elsewhere (matrix 7.0 s at
  -O0, 2.9 at -O2: gcc can't move may_alias loads out of loops).
- **`C2_get_AST()`: what c2 knows of a file, without compiling it** (M) *(MR)*: for syntax colourers and
  editors (Replay²'s, an LSP): parse only, no code made, and hand back each token with its kind and what
  it names (a type, a function, a macro, a field, a local, a keyword, a unit like `10km`), its line and
  column, plus the declarations (scopes, where each name is declared) and the errors so far.  A file that
  doesn't compile still gives what parsed.  Shape: `const C2Ast *C2_get_AST(C2 *c2, const char *file,
  const char *source)` (NULL source: read the file), a flat array of `{kind, line, col, len, decl}` and a
  string table, freed with the instance; `c2 --ast file.c2` printing it as JSON for tools outside C.
  What's there to start from: the lexer's word table, the preprocessor's tokens (macros expanded or
  not: both views wanted, the colourer shows the source as written), the parser's symbol tables.  With
  the syntax tree (postponed below) it's the tree itself; before it, a parse with code emission off
  (`bk.type_only` across the whole unit) and a token log.  Cost: the front end only (~1/5 of a compile
  today; the runtime's part comes from the snapshot).

- **printf's exact digits** (S-M) *(MR)*: c2's printf is stb_sprintf's (the same output on every
  platform, faster than MSVC's).  It stops being exact past 17 significant digits (`%f` of 1.4e19:
  ...130 where glibc and Windows' UCRT print ...128) and rounds a tie half up (`%g` of 1.015625: 1.01563;
  glibc 1.01562, half to even).  Precisions past 15 already go to the system's printf.  The way: an
  exact path in stb's float formatting (big-integer digits when the value has more than 17, ties to
  even), as a patch over 3rd/stb_sprintf.h kept small, or the system's printf for `%f` of values past
  1e17 too.  It changes what printf prints, on every platform: decide first.  (algo-c/maceps,
  lacc/convert-unsigned-float are skipped for it.)
- **Variable-length arrays past the first dimension** (L): `int a[][n]`, `int (*p)[n]`, `sizeof(int [n])`,
  `int arr[n][m]` (c2 takes a variable first dimension only).  Types whose size is known at run time:
  each dimension an expression evaluated once where the type is met, kept in a hidden local, and
  indexing, pointer arithmetic and sizeof reading it.  Optional since C11 (`__STDC_NO_VLA__`), and MSVC
  has none, so only for C99 code that needs it (lacc's 7 vla-* tests are skipped for it).
- **Left by the imported suites, besides**: `$` in names, `sizeof(void)`, implicit int, a zero-size
  struct (GCC extensions or C89; each test's `.skip` says which).

### 3. Postponed
- **A syntax tree** (L), on hold Dec/2026 *(MR)*: parse to a tree, then lower it.  Tuples, destructuring and generics become nodes
  instead of text rewrites (`ds__N`, bodies kept as text and lexed again; Dec/2026: a tuple's `(`→`{` in the
  source itself, gone: its list is read directly); gone: `save_lex`/
  `restore_lex` for rewrites, `emit_mark`/`emit_rollback`, `tuple_ahead`/`tuple_cast_ahead`, `gen_context`
  (errors point at the real line).  Expected cost ~10-20% of the front end, small next to MIR's codegen.
  Kept instead: destructuring and for-each write the C they stand for and read it (as a macro would);
  generics keep their bodies as text, read again per version (as templates are).
- **Native executables with debug info** (L), Dec/2026 *(MR)*: object files (ELF, Mach-O, COFF) with DWARF /
  CodeView, so a C² program is debugged as itself (today: `c2 -C`, then a C compiler).  github.com/bbodi/tinygen
  does that (x86-64 and arm64; no JIT, so beside MIR, not instead of it); young yet (Dec/2026: no releases).
- **Eval, the rest** (S-M): a call's arguments as expressions (`heal(hero, level * 2)`: today a global, a
  part of one or a literal), locals of a paused frame (the debugger's `C2_local`), `?:`, and `+=`.
- **`c2 pkg`, the rest** (M) *(MR)*: done: `c2 pkg add main.c2` installs what
  the program and its packages import (Dec/2026).  Left: versions side by side (`pkg/vec2@3f5a9c0/`: two
  programs, or a program and a package, pinning different commits of one package: today the last
  `c2 pkg add` wins); testing a package (`c2 pkg test`: its `test.c2`).
- **`[attr]`, a shorter `[[attr]]`** (S) *(MR)*: in `.c2` files only.  `[free] void buf_free(buf *b)`,
  `int hp [clamp(0, 100)];`.  The catch: `[` is also an array's size and a subscript, so the short form
  goes only where an array can't be: before a declaration's type, after a function's `)`, and after a
  declarator only when the brackets hold an attribute's name (`[clamp(...)]`, `[skip]`: a known
  attribute, or `name(` / a name that isn't a constant in scope); `int a[N]` stays an array, and
  `[[...]]` always works.  To decide: whether an unknown name in `[x]` after a declarator is an error or
  an array size.  Doubtful *(MR)*: attributes also go after a declarator, before the `;`, so
  `int a[2][hp];` reads as an attribute, or as a second dimension once a `constexpr int hp` is
  declared some lines above, and the meaning changes with no error.  Probably not worth it as it is.
- **`_Alignas` on a variable** (S-M): honoured for struct members only; a global or a local
  `_Alignas(4096) char pool[4096];` gets the usual 16 (MIR's data items take no alignment: a bigger
  item and the symbol at its aligned offset, or a MIR change).  Found Dec/2026.
- **Tuples, the rest** (S) *(MR)*: tuples done (Dec/2026).  Left: a tuple literal as a container's
  argument (`xs.push((1, "a"))`: the container macros don't say what they want; `((int, string)){1, "a"}`
  today); `r.1.0` on a tuple in a tuple written without spaces is lexed as one number when the pieces
  aren't tuples.
- **Generics, the rest** (M) *(MR)*: generic functions done (Dec/2026: a version per argument types, at
  the end of the unit).  Left: naming the types where a call can't show them (`zero(int)()`, a `T` in
  the result only); generic structs (`pair(int, string)`); a generic next to overloads of the same name;
  a generic called from a global's initializer (a function's body only, today); versions shared between
  units.
- **Case ranges** (S) *(MR, postponed Dec/2026)*: `case 1..10:`, `case 'a'..'z':`, and `case 10..=100..5:` (10 to 100, every
  5th), with the meaning `for (i : a..b)` gives them: `..` leaves the end out, `..=` keeps it, so
  `case 'a'..'z':` would miss `'z'` (`'a'..='z'` is the one to write; an error could catch `..` with a
  char).  GNU C's `case 1 ... 10:` (both ends in) could be taken too.  The switch keeps a table of cases:
  a range becomes a compare pair before it, a step a remainder test.
- **`.2.c` files** (S) *(MR, a passing thought)*: C² in `name.2.c`, so every editor colours it as C with
  no setup (C²'s syntax is C's, mostly).  c2 would read `.2.c` as `.c2` (a `.c` today).  Against: C
  tools take it for C (a Makefile's `%.c` rule, an IDE's build, `cc *.c`) and fail on it.  Today's
  way: tell the editor (VS Code `"files.associations": {"*.c2": "c"}`, vim `// vim: ft=c`) and GitHub
  (`.gitattributes`: `*.c2 linguist-language=C`).
- **The runtime compiled once per process: a snapshot** (L) *(MR: begun Dec/2026, see Next: its first half, the preprocessing and pre-scan, done)*.  A trivial
  .c2 program takes ~45 ms (c2 -O2; ~70 ms a debug build), its own code ~2 ms: the rest is the runtime
  (4,500 lines) read, parsed and compiled again by every compile and every C2 instance (a host with 11
  scripts: 11 times at start-up, and again on each hot reload).  The idea: compile the runtime once,
  then save the state at that point and start each later compile from a copy of it.  Two halves:
  - c2's side: the front end's state after the runtime (types, structs, typedefs, functions,
    globals, macros, modules, ~245 globals; `reset_compiler_state` lists them) copied out of the
    compile's heap into a snapshot, and back in before each compile.  Keyed by what changes the
    runtime's text: `-g`, `-det`, the target, `-D`s, the host's `C2_declare`s.
  - MIR's side: the runtime's functions as MIR, loaded into each new context without generating them
    again (`MIR_write` to memory once, `MIR_read` per instance; or, better, a MIR change to copy a
    module between contexts).  Each instance still gets its own runtime: its own heap slots,
    allocator stack, interned text, try/throw state, so isolation, `C2_sandbox` and hot reload stay
    as they are.
  First step (M): the big fixed arrays to the block tables (`TBL`, allocated as used), so the state to
  save is only what a compile filled.  c2's static data is ~8 MB today (pages are only taken when
  written): `tfns` 2.2 MB, `enum_vals` 1.1 MB, `vars` 576 KB, `mexports` 528 KB, `addr_taken` 512 KB,
  `enum_infos`, `pending_inits`, `static_vars`, `module_path` 256 KB...  Also needed for threads (as
  thread-locals they'd be 8 MB a thread), and it lifts their fixed limits (16,384 throwing functions,
  8,192 enum values, 2,048 locals a function).
  Expected: a compile at ~5-10 ms.  It's also the ground for compiling on threads: the state becomes
  data that can move to thread-locals.  Dropped on the way: sharing one compiled runtime between
  instances by address (one heap and allocator stack for all scripts: unsafe).
- **`setjmp` / `longjmp`** (S-M) *(MR, not sold)*: C² has neither (`<setjmp.h>` gives the type only);
  they're the last thing `c2 c2.c` lacks (c2.h's error recovery).  The likely way: no unwinding, just
  the registers, as `C2_guard` already does on Windows: `setjmp(jb)` a macro capturing the context in
  the calling function itself (`RtlCaptureContext`; `_setjmp` on Linux and macOS) and then reading a
  value kept in `jb` (0 at first); `longjmp(jb, v)` sets it and restores (`RtlRestoreContext` /
  `_longjmp`).  Windows' own `longjmp` unwinds by SEH, and MIR's frames have no unwind data: not that.
  A `jmp_buf` of a `CONTEXT` (1,232 bytes, 16-aligned).  As in C, a local changed between the two may
  come back old unless `volatile`; worse under MIR, which doesn't know `setjmp` returns twice (it may
  keep a value in a register across it).  Coroutines (a stack per `setjmp`, the rest of the function
  run on it, `longjmp` abandoning it) fit only an `if (setjmp(b)) ... else ...` shape: no.  Held back:
  the volatile caveat bites silently.  The other way for `c2 c2.c` alone: c2.h's recovery on C²'s
  `try` / `throw` when `__C2C__`.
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
- **The allocators' stack and counters per thread** (M), on hold, Dec/2026 *(MR)*: C² programs run one thread
  (no atomics, no C11 threads; `try`/`throw`, coroutines and the stale checks are one copy each too).  One
  piece alone wouldn't make a threaded program safe: it goes with C² threads, if they come (the host's
  thread-local block for the runtime's state, `__c2_thread()`, and atomic counters once a second thread
  shows up).
- **The block's word in 8 bytes, not a 16-byte pad**, Dec/2026 *(MR)*: the pad holds two words, the owner
  (48 random bits, generation, slot) and the size asked for (`realloc`'s copy, `allocator_size`,
  `used`); one word can't hold both, and 16-aligned blocks need the 16 bytes anyway.  8 bytes a block
  isn't worth a weaker owner check.
- **Splitting c2.h into source files** (amalgamated at build time), Dec/2026 *(MR)*: two copies of the
  same code confuse contributors: some fix the amalgamated file and leave the sources untouched, others fix a
  source and never rebuild the amalgamation, others can't tell why the logic is there twice.  c2.h stays
  one file, the only copy, for as long as that works.  The 1.0.3 rebuild works inside it (sections, not
  files).
- **The package manager out of c2.c** (a separate `c2-pkg`), Dec/2026 *(MR)*: one tool is simpler for
  people; `c2 pkg` stays in c2.c.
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
