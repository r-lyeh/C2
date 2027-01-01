# Embedding C²

C² is a library first: a game or tool compiles scripts at run time and calls them through plain
function pointers.  The README has a short example; this is the whole picture.  Every function is
documented in [`c2.h`](../c2.h), the API at its top.  `c2.h` is also the compiler, as stb's libraries
are: one file of the program defines `C2_IMPLEMENTATION` before including it; the others include it
alone, for the declarations.

```c
#define C2_IMPLEMENTATION                            /* in one file of the program */
#include "c2.h"
typedef struct { float x, y, z; } Vec3;
Vec3 vec3_add(Vec3 a, Vec3 b);                       /* a host function */

C2 *c2 = C2_new();
C2_declare(c2, "typedef struct { float x, y, z; } Vec3;");          /* types every script sees */
C2_add_function(c2, "Vec3 vec3_add(Vec3 a, Vec3 b);", (void *)vec3_add);   /* scripts just call it */
C2_add_variable(c2, "int score;", &score);                              /* ...and use score */
const char *err = C2_compile_file(c2, "game.c");  /* "" on success, else the errors */
if (*err) puts(err);
Vec3 (*update)(float) = (Vec3 (*)(float))C2_get(c2, "update");
update(dt);
C2_compile_file(c2, "game.c");                      /* hot reload; on error the old code stays */
C2_load(c2, "sdl.h", "SDL2");                       /* bind a C library: header + SDL2.dll/.so/.dylib */
C2_delete(c2);
```

- Define `C2_IMPLEMENTATION` in one file before `#include "c2.h"`, and build `3rd/mir.c` and
  `3rd/mir-gen.c` (MIR) with the program.  (`cc -DC2_NO_MAIN c2.c` also gives the library alone.)
- `C2_compile(c2, filename, source)` and `C2_compile_file()` return `""` on success, or the error messages. 
- `C2_errors()` has all diagnostics of the last compile, warnings included.
- `C2_add_function(c2, "prototype;", fn)` and `C2_add_variable(c2, "type name;", &var)` declare a host
  symbol once for every script, which then uses it without repeating the prototype (and gets an error if
  it declares it differently); `C2_declare` adds the types they need.  `C2_add_symbol(c2, name, addr)`
  is the untyped form: the script declares the symbol itself.
- `C2_set_options(c2, "-g -I 3rd -DLEVEL=3 -eager")` sets several things at once, with the `c2` command's
  options: from a settings file, or the host's own command line.  Names with spaces go in quotes
  (`-I "my dir"`).  It returns `""`, or what is wrong (`unknown option '-foo'`; those before it are set).  It has
  `-g -gg -O0..-O3 -eager -lazy -jN -i -det -sandbox -rpmalloc -noruntime -v --stats --structs[=names]
  --trace[=names] --profile[=seconds,names] -Idir -Dname[=value] -lname -load header.h,library`; each has a function too:
- `C2_use_interpreter(c2, 1)` runs scripts with MIR's interpreter instead
- `C2_set_opt_level()` tunes code generation
- `C2_set_lazy()`  has a faster boot time but there is a penalty for each function on its first call.
- `C2_sandbox(c2, 1)` (off by default) makes the next compiles' scripts unable to delete, rename or write
  files, start programs or load libraries: `remove`, `unlink`, `rename`, `fopen` for writing, `system`,
  `popen`, `exec*`, `dlopen`, `MoveFileExA`... fail when called (errno `EPERM`; a save just returns false),
  and nothing else is looked up by name in the C library or the OS (an error at compile time).  The
  host's own symbols and the libraries it loaded still work.  `exit()` and `abort()` don't end the host:
  the script returns from every function (defers run) and `C2_exited(c2, &code)` says it exited.  It guards against a script's mistakes, not
  against hostile code: C can still write anywhere in the process.
- Surviving a crash: `C2_guard(c2, fn, ud)` runs `fn(ud)`, host code that calls the program's functions,
  so that a crash in it (a bad memory access, a division by zero, a stack overflow, an illegal
  instruction, `abort()`) comes back as an error instead of ending the host.  It returns `""` when `fn`
  returned, else what happened, with the script call stack when compiled with `C2_set_debug`.  The
  program is then set aside, until a compile succeeds: `C2_guard` returns the same message without
  calling `fn`, and `C2_faulted(c2)` is 1.  What the program allocated and the globals it changed stay as
  they were (a wild write before the crash may have damaged them: with an arena, below, it lands in
  the scripts' own memory, not the host's).  The guard costs a `sigsetjmp` (POSIX, no system call) or a
  `RtlCaptureContext` (Windows) per `C2_guard`, nothing per script call inside it.  Guards nest; the
  host's own signal handlers are put back after the last one, and called for crashes outside guards.
  ```c
  void tick(void *ud) { update(*(float *)ud); draw(); }       /* script functions, from C2_get */
  const char *crash = C2_guard(c2, tick, &dt);
  if (*crash) { editor_show_error(crash); }                    /* fix the script, save: it compiles again */
  ```
- The host's own allocator: `C2_set_allocator(c2, a)`, with `a` one function in the runtime's shape
  (`a(NULL, n, opts)` malloc, `opts` the alignment with its top bit set when zeroing isn't needed;
  `a(p, 0, 0)` free; nothing else is asked).  From the next compile it sits at the bottom of the
  programs' allocator stack (runtime/heap.c2) in place of the C library's: their `malloc`, `strdup`,
  strings, arrays and maps come from it.  Its blocks carry C²'s 16 bytes in front, so a block a program
  hands the host goes back through the program's `free` (`C2_get(c2, "free")`), not straight to `a`.
  `NULL`: the C library's again.
- A big program's machine code is made by one thread per core, all of it before `C2_compile` returns, even with `C2_set_lazy`.  To keep to
  the calling thread: `C2_set_jobs(c2, 1)`; `C2_set_jobs(c2, n)`: n threads, always.
- rpmalloc for the programs, the host's own malloc untouched: `C2_rpmalloc(c2, 1)`, in a host built with `-DC2_RPMALLOC` and
  `3rd/c2-rpmalloc.c` (it returns 0 without them).  A block of theirs that the host frees goes through their `free`.
- An arena per instance: `C2_set_arena(c2, 1, max_bytes)` makes the next compiles' `malloc`, `calloc`,
  `realloc`, `free`, `strdup` and `strndup` (and so the runtime's strings, arrays and maps) take memory
  from chunks this `C2` owns.  A script's wild writes then can't reach the host's heap, and a crash
  inside `malloc` can't leave the host's allocator half-updated.  `max_bytes` caps what the programs
  hold at once (0: no limit; past it `malloc` returns `NULL`), `C2_arena_used(c2)` says how much they
  hold, and `C2_arena_stats(c2, &used, &peak, &mapped, &frozen)` (any pointer may be `NULL`) also the
  most held at once, the bytes taken from the system and the part a crash froze.  The memory outlives reloads (`[[persist]]` globals point into it); after a crash caught by
  `C2_guard` it is frozen, kept but never written again, and new memory comes from new chunks; all of
  it goes with `C2_delete`.  Freeing a pointer the C library gave (a host's string) gives it back to
  the C library.  Size classes with a free list each, 1 MiB chunks, blocks over 64 KiB in chunks of
  their own; no lock (one thread).  Any number of instances can have one: each gets its own `malloc` and
  company, small functions made for it with its arena built in.
- Files that aren't on disk: `C2_set_file(c2, "engine.h", text)`, and a script's `#include "engine.h"`, `#import "ui"` (`"ui.c2"`), or
  `C2_compile_file(c2, "levels/1.c2")`, reads `text`. Before compiling; `NULL` takes it away. For a header with the host's own
  functions, or scripts inside a pak. What's in memory comes before what's on disk, except the C library's `<stdio.h>` and the like.
- A program in several files: `C2_add_file(c2, "util.c")` (or a `.c2`), before compiling, adds a file
  to the next compiles of that `C2`.  Each is a translation unit of its own, as with a C compiler and a
  linker: its `static` names and its types are its own, its other functions and globals the program's.
  A `.c` main file can have `.c` files only.
- `C2_stats(c2)`: a report of the last successful compile, for a person (not a format to parse): its
  time (preprocessing, parsing, linking), lines read (local: the program's own `.c` files; library:
  `"x.h"` headers; system: `<x.h>` and the runtime; and the total), macros,
  functions (local, library and system, as the lines, and how many module functions were left out unused),
  MIR instructions, data sizes, what it imports and its own functions and globals.  `c2 --stats
  file.c` prints it when the program ends.
- `C2_stats_code(c2)`, `C2_stats_data(c2)`: the same compile's functions and globals, one a line,
  local first, then library and system: file:line, the declaration (`static int twice(int x)`), and
  MIR instructions or size.  `c2 --stats-code`, `c2 --stats-data`.
- `C2_set_stats(c2, 1)`, before compiling: `C2_stats` then also reports the program's run so far:
  memory (allocations, frees, reallocations, peak bytes and blocks, what is still unfreed), files
  (opened, left open, bytes read and written), the console, sockets (opened, left open, bytes received
  and sent), `main()` calls with `C2_run_main` and their time, the total time and the exit code
  (`exit()`'s too).  The counters are the process's, shared by every C2 counting: for one program at a
  time.  Blocks are counted by address, so a script's own arena or allocator doesn't confuse them.
- `C2_signature(c2, "sqrt")`: a function's declaration by its name, for a tooltip or a console: `double sqrt(double x)`,
  `void Hero_hit(Hero *h, int damage = 10)`; overloads one a line, NULL when there is none.  It knows what the last
  successful compile knew, called or not: the script's functions, the host's (`C2_add_function`), its modules' and the
  C library's (in a `.c2` always; in a `.c`, those of the headers it includes).  Types are the compiler's:
  `size_t` reads `unsigned long`.  Copy the text to keep it: the next call replaces it.
- The program's functions, by name: `C2_list_functions(c2, 1)`, then after each compile
  `C2_functions(c2, &n)` lists the functions the program's own files define, `.c` files too (no runtime
  needed): name, prototype as text (`"V2 v2add(V2 a, V2 b)"`), parameter count, the function, and
  `call(args, result)`, a thunk that takes each argument from a pointer to it and stores the result:
  enough to call any of them with values a binding (Lua, a console) has at run time.  Variadic functions
  and ones whose types can't be written as a declaration are left out.
- Errors as records: `C2_diagnostics(c2, &n)` gives the last compile's messages as `{file, line, column,
  severity, message}` (2 error, 1 warning, 0 note), for an editor's gutter; the same text as
  `C2_errors`.  The column: the name the message is about, or the token where the compiler stopped; 0 when it isn't known (a line
  with macros).  `c2 --json` prints them.
- A debugger for running scripts, as Lua's debug hooks (`lua_sethook`, `lua_getstack`, `lua_getlocal`,
  `lua_setlocal`), on scripts compiled with `C2_set_debug(c2, 1)`: `C2_set_hook(hook, mask, ud)` calls `hook(event,
  ud)` on `C2_HOOK_LINE` (every statement), `C2_HOOK_CALL` / `C2_HOOK_RETURN`, or `C2_HOOK_BREAK` (a
  statement on a `C2_breakpoint(file, line, 1)` line; with only that in the mask the lines are checked in
  C² and the hook hears nothing else).  The hook runs inside the script: to pause, don't return (run the
  editor's UI loop there); step with `C2_depth()`.  In it, `C2_frame(level, &info)` gives each frame's
  function, file, line and variable count, `C2_local(level, i, &local)` a variable's name, kind, size and
  address (read or write it), `C2_local_text` its value as text (`"hp = 75"`), `C2_local_set(level, i,
  "120")` a new value for a number, char or bool.  The cost: a load and a branch per statement while no
  hook is set.  `tour/64_embedding.c` shows it all, run by `c2` itself.
- A script that never ends: `C2_interrupt(thread)`, from another thread, has the hook called at the script's next statement, on the
  script's thread, with `C2_HOOK_INTERRUPT`.  `thread` is what `C2_thread()` returned there.  In the hook, `C2_backtrace()` says where it is, and
  `abort()` ends it: the `C2_guard` it was called through returns.  `C2_set_hook(hook, C2_HOOK_INTERRUPT, ud)`: only for this.
- Lockstep and replays: `C2_set_deterministic(c2, 1)` (`c2 -det`) makes the next compiles give the same
  results on x86 and ARM, Windows, Linux and macOS: a division by 0 crashes everywhere, `INT_MIN / -1`
  wraps, a float to int conversion out of range is the same (NaN 0, else the nearest end).  Integers wrap
  and float arithmetic is plain IEEE (no fused multiply-add) either way.  The math functions (`sin`,
  `pow`, `lgamma`...) are runtime/libm.c2's, the same bits everywhere and under 1 ulp; each is `[[weak]]`,
  so a script's own `sin` replaces it.
- `C2_set_trace(c2, "hero_*,main")`: the next compiles' calls of those functions print a line each on stderr, with their arguments (`"*"`: the
  program's own, `"**"`: the runtime's too, `NULL`: none, the default).  `c2 --trace`; see LANGUAGE.md.
- `C2_set_trace_name(f)`: what those lines call a pointer to a struct, `hit(me=Player#1, by=3)` and not its address:
  `int f(char *out, int size, const char *type, void *pointer)` writes the name and returns 1, or 0.
- `C2_set_profile(c2, "*", 10)`: where the time goes in the next compiles' functions: a table on stderr every 10 seconds (0: no) and when
  `C2_run_main` or the process ends.  `c2 --profile`; see LANGUAGE.md.
- Debugging: `C2_set_debug(c2, -1)` (or 1, with a debugger: `C2_set_hook`, whose code takes twice as long to make) makes the next compiles keep a script call stack (a store per
  statement and a few per call, and each change of a variable stored: two or three times as slow on
  tiny calls and loops, typical code much less; see LANGUAGE.md); crash reports show each frame's parameters and variables.  `C2_set_debug_files(c2, "scripts/*")`: for those
  files only (`"!3rd/*"`: all but those), and the rest runs at full speed.  `C2_backtrace()` returns it, innermost
  first (`  update() at game.c2:42`), say from a host function a script called; `C2_crash_handler(1)`
  prints it when the program crashes (a bad pointer, a division by zero, `abort()`...), then lets it crash
  as before.  Without `-g` it still names the function (that of the last compile), or says the crash was
  c2's own while compiling; a script's `__on_crash(func, file, line)` replaces the report.  `c2` always
  installs it; `c2 -g` adds the call stack.  Coroutines keep their own stacks.  For breakpoints and stepping, `c2 -C`
  writes `#line` directives: gdb, lldb or Visual Studio then show the `.c2` lines of the generated C.
- Script functions use the platform C calling convention, structs by value included, so both sides call each other through plain function
pointers.
- `C2_load(c2, header, library)` binds a C library: scripts compiled afterwards see the header's
  declarations (as if they `#include`d it) and its functions resolve from the library.  `library` has no
  extension: `"SDL2"` loads `SDL2.dll` on Windows, `libSDL2.dylib` or `SDL2.dylib` on macOS, `libSDL2.so`
  or `SDL2.so` elsewhere, from the system's search path or the current directory (a path may come
  first: `"libs/SDL2"`).  Common header decorations (`__declspec`, `__attribute__`, `__cdecl`...) are
  ignored.  On Windows mind `long`: it is 64-bit in C², 32-bit in MSVC-built libraries.
  `C2_unload(c2, header)` drops it from the next compiles; the library is closed once a new program
  replaced the current one.  `header` NULL: the functions alone.  The
  command line has `-load header.h,library`, and `-llibrary`.  A script can bind a library
  itself, LuaJIT's ffi style: `#include` the declarations, then `#import "SDL3"` (in .c2 files) or
  `#pragma comment(lib, "SDL3")` (MSVC's spelling, in .c files too): the same search as `C2_load`, plus
  the script's folder and c2's, or an exact file name (`"libSDL3.so.0"`).  `c2 -C` output links it as
  any C program would.
- Threads: each thread compiles its own instances, several at once; a program compiled on one thread may
  run on another (an instance: one thread at a time), even after the compiling thread has ended: its call
  stack (`C2_set_debug`), the hook and its throws are the running thread's.  What the compiler keeps between compiles is the
  thread's (~35 MB once it has compiled scripts with the runtime): `C2_thread_end()` gives it back when a
  thread is done with C².
- Hot reload: compiling again replaces the program.  A failed compile changes nothing.  A successful
  one invalidates every address the old program gave out (functions, globals, string literals, static
  data): `C2_get` again what you keep; memory the script `malloc`ed stays valid.  Don't recompile from
  inside a script call.  `C2_keep_previous(c2, 1)` keeps the old program until `C2_release_previous`, so
  the host can copy from it (`C2_get_previous`).  In the script, `[[persist]] int score;` keeps a global's
  value across reloads (a persisted function pointer moves to the new function of the same name; a closure, to the new
  program's code if its text and what it captured are the same, else it is empty, with a warning), and
  `void __on_reload(void)`, if defined, runs after each reload.  When its type changes and the script
  imports the runtime, a persisted struct moves field by field: fields match by name, numbers convert,
  enums keep their value's name, arrays, maps and sets keep their items, strings move; a field that
  can't starts again from its initializer (with a warning), one the new type dropped is freed.
  `C2_safe_reload(c2, 1)` refuses a compile while a script function is running (a script that calls
  the host, which compiles).  Without
  the runtime, a changed type starts again.  Details in `c2.h`.
- `C2_runtime(c2, 0)` compiles `.c2` scripts without the automatic `#import "runtime"`.
  `C2_runtime(c2, 2)` reads its maps, reflection, hashing, interning, documents and saving/loading only
  when the script uses them (the `c2` tool's way; a hello world compiles ~2.3x faster).  An error compiles
  it again with all of them, so scripts compile as before; but what the host asks after the compile
  (`C2_reflected`, `__c2_globals`, `C2_eval`) is there only if the script uses reflection or eval itself,
  and the runtime's `[[weak]]` defaults (`malloc`, `free`, `strdup`...) only if the script uses them
  (`C2_get(c2, "free")` may be NULL).
- Compiles after the first in a process start from the runtime's snapshot (the preprocessed and
  pre-scanned runtime, kept by the first: same folders, flags, -D, -I, declarations): ~27% faster each.
