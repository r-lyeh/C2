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
| **Functions** | [15 nested](15_nested_functions.c2), [16 overloaded](16_overloaded_functions.c2), [17 default arguments](17_default_arguments.c2), [19 named arguments](19_named_arguments.c2), [21 a call per argument](21_unrolled_calls.c2), [20 array lengths checked](20_arraylen_arguments.c2), [18 on function pointers](18_funcptr_arguments.c2), [60 weak ones](60_weak_functions.c2) |
| **One function for every type** | [73 generics](73_generics.c2), [74 on lists: slice, sorted, each, filter, enumerate, zip](74_lists.c2) |
| **Closures** | [76 captures, `closure(...)`, C callbacks](76_closures.c2), [77 threads from them](77_threads.c2) |
| **Several results, taking apart** | [71 tuples](71_tuples.c2), [70 `let (a, b) = ...`](70_destructuring.c2) |
| **Structs** | [23 names are types](23_struct_names.c2), [24 `.` on pointers](24_struct_pointers.c2), [25](25_implicit_constructors.c2) and [26 constructors](26_explicit_constructors.c2), [27 methods](27_methods.c2), [28 inheritance](28_inheritance.c2), [29 methods on numbers and text](29_literal_methods.c2), [31 operators](31_struct_operators.c2), [32 swizzles](32_swizzles.c2) |
| **Memory: who frees** | [30 destructors](30_destructors.c2), [33 copies](33_copy_operator.c2), [34 structs that own](34_struct_ownership.c2), [75 unions that own](75_tagged_unions.c2), [45](45_allocators.c2), [46](46_allocator_scopes.c2) and [47 allocators](47_custom_allocators.c2) |
| **Strings** | [37 strings](37_strings.c2), [40 f-strings: numbers in a text](40_fstrings.c2), [38 operators](38_string_ops.c2), [39 find, split, match](39_string_search.c2) |
| **Lists, dictionaries, sets** | [41 arrays: push, find, sort](41_arrays.c2), [74 list literals and functions](74_lists.c2), [42 maps](42_maps.c2), [43 sets](43_sets.c2), [44 inside each other](44_containers.c2) |
| **Files and data** | [49 save and load a struct](49_serialization.c2), [50 any JSON5 or XML](50_documents.c2), [48 reflection](48_reflection.c2), [51 `eval()`](51_eval.c2), [52 a variable by its name](52_globals.c2) |
| **Errors** | [53 try and throw](53_try_throw.c2), [54 call stacks](54_stacktrace.c2), [68 tests](68_tests.c2) |
| **Coroutines, hooks** | [56 coroutines](56_coroutines.c2), [57 `yield`: values one by one](57_yield.c2), [59 a hook at every function](59_hooks.c2) |
| **Several files, packages** | [35](35_exporting_modules.c2) and [36 modules](36_importing_modules.c2), [72 packages from GitHub](72_packages.c2) |
| **C libraries, embedding** | [61 SDL3 in .c2](61_ffi_sdl3.c2), [62 in .c](62_ffi_sdl3.c), [63 with `dlsym`](63_dlsym_sdl3.c2), [64 C² in your program](64_embedding.c), [65 hot reload](65_hot_reload.c), [66 a sandbox](66_sandbox.c), [67 to C](67_to_c.c2) |
| **The rest** | [22 attributes](22_attributes.c2), [58 `countof`](58_countof.c2), [69 units: `10km`](69_units.c2), [14 `f()` is `f(void)`](14_empty_params_functions.c2) |
