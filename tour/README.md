# The C² tour

One feature per file, in a few lines each, in teaching order: every demo uses only what the earlier ones
showed, plus one new idea, and related ideas sit next to each other.  Read them in order preferrably.

`make test c2-tour` verifies them all.

`make tour` runs them one after another, which is roughly equivalent to:

    if exist ..\c2.exe for %i in (??_*) do type %i && ..\c2 %i && pause        && rem Windows
    for f in [0-9][0-9]_*; do cat $f; ../c2 $f; read; done                             ## Linux, macOS

## Index

| Looking for... | See |
|---|---|
| **The basics** | [01 no includes](01_no_includes.c2), [02 zeroed locals](02_zeroed_locals.c2), [05 entry points](05_entrypoints.c2), [06 types](06_types.c2), [07 enums](07_enums.c2), [08 numbers](08_numbers.c2), [09 characters](09_characters.c2), [11 casts](11_casts.c2) |
| **Preprocessor** | [03 preprocessor](03_preprocessor.c2), [04 macros that stay in their header](04_scoped_macros.c2) |
| **Blocks and loops** | [10 a block's value](10_statement_expressions.c2), [12 declarations in an `if`](12_ifs.c2), [13 `for (x : xs)`, ranges](13_for_ranges.c2), [55 `defer`](55_defer.c2) |
| **Functions** | [15 nested](15_nested_functions.c2), [16 overloaded](16_overloaded_functions.c2), [17 default arguments](17_default_arguments.c2), [19 named arguments](19_named_arguments.c2), [21 a call per argument](21_unrolled_calls.c2), [20 array lengths checked](20_arraylen_arguments.c2), [18 on function pointers](18_funcptr_arguments.c2), [59 weak ones](59_weak_functions.c2) |
| **One function for every type** | [72 generics](72_generics.c2), [73 on lists: slice, sorted, each, filter, enumerate, zip](73_lists.c2) |
| **Closures** | [75 captures, `closure(...)`, C callbacks](75_closures.c2), [76 threads from them](76_threads.c2) |
| **Several results, taking apart** | [70 tuples](70_tuples.c2), [69 `let (a, b) = ...`](69_destructuring.c2) |
| **Structs** | [23 names are types](23_struct_names.c2), [24 `.` on pointers](24_struct_pointers.c2), [25](25_implicit_constructors.c2) and [26 constructors](26_explicit_constructors.c2), [27 methods](27_methods.c2), [28 inheritance](28_inheritance.c2), [29 methods on numbers and text](29_literal_methods.c2), [31 operators](31_struct_operators.c2), [32 swizzles](32_swizzles.c2) |
| **Memory: who frees** | [30 destructors](30_destructors.c2), [33 copies](33_copy_operator.c2), [34 structs that own](34_struct_ownership.c2), [74 unions that own](74_tagged_unions.c2), [45](45_allocators.c2), [46](46_allocator_scopes.c2) and [47 allocators](47_custom_allocators.c2) |
| **Strings** | [37 strings](37_strings.c2), [40 f-strings: numbers in a text](40_fstrings.c2), [38 operators](38_string_ops.c2), [39 find, split, match](39_string_search.c2) |
| **Lists, dictionaries, sets** | [41 arrays: push, find, sort](41_arrays.c2), [73 list literals and functions](73_lists.c2), [42 maps](42_maps.c2), [43 sets](43_sets.c2), [44 inside each other](44_containers.c2) |
| **Files and data** | [49 save and load a struct](49_serialization.c2), [50 any JSON5 or XML](50_documents.c2), [48 reflection](48_reflection.c2), [51 `eval()`](51_eval.c2), [52 a variable by its name](52_globals.c2) |
| **Errors** | [53 try and throw](53_try_throw.c2), [54 call stacks](54_stacktrace.c2), [67 tests](67_tests.c2) |
| **Coroutines, hooks** | [56 coroutines](56_coroutines.c2), [58 a hook at every function](58_hooks.c2) |
| **Several files, packages** | [35](35_exporting_modules.c2) and [36 modules](36_importing_modules.c2), [71 packages from GitHub](71_packages.c2) |
| **C libraries, embedding** | [60 SDL3 in .c2](60_ffi_sdl3.c2), [61 in .c](61_ffi_sdl3.c), [62 with `dlsym`](62_dlsym_sdl3.c2), [63 C² in your program](63_embedding.c), [64 hot reload](64_hot_reload.c), [65 a sandbox](65_sandbox.c), [66 to C](66_to_c.c2) |
| **The rest** | [22 attributes](22_attributes.c2), [57 `countof`](57_countof.c2), [68 units: `10km`](68_units.c2), [14 `f()` is `f(void)`](14_empty_params_functions.c2) |
