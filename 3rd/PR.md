# Local changes to 3rd/, and what went upstream

Every change we make to vendored code is marked `C²:` in the code and listed here, with whether it has
been sent upstream.  When updating a library, keep these unless upstream has the fix.

| File | Change | Upstream |
|---|---|---|
| `mir-x86_64.c` | Windows lazy-generation stub: address offsets, and stack alignment at the hook call | sent: pull request 1 below |
| `mir-gen-aarch64.c` | Apple `va_start` skips the named arguments passed on the stack | not yet: pull request 2 below |
| `stb_sprintf.h` | `INT_MIN` / `LLONG_MIN` negated as unsigned (signed overflow, miscompiled at `-O2`) | not yet: worth sending (nothings/stb) |
| `stb_sprintf.h` | `nan` / `inf` (and `NAN` / `INF` for `%E` `%G`), a NaN without its sign | ours: C's spelling where stb prints `NaN` / `Inf` on purpose |
| `minicoro.h` | none: v0.2.0 as released | |
| `zloc.h` | none (C² supplies the missing functions in `runtime/tlsf.c2`) | not yet: issue 3 below (peterigz/zloc) |

MIR's author seems to be inactive, so both MIR patches are written out
in full here, for anyone vendoring MIR.  `git log --oneline -- 3rd/` lists every commit that touched
these files, should an unmarked change ever be suspected.

## The details

**mir-x86_64.c, Windows lazy generation**.  `_MIR_get_wrapper`'s stub writes the called
function, the context and the hook's address into its own code at fixed offsets; on Windows two 5-byte
`mov`s come first, and the offsets (2, 12, 22, 31) didn't count them: the addresses overwrote the
instructions, and every lazily generated function crashed on its first call.  Now 12, 22, 32, 41.  And
`_MIR_get_wrapper_end` aligned the stack 8 bytes off (`rsp - (rsp & 15) - 0x28`), so the hook, MSVC
code, crashed on aligned SSE spills; now `- 0x40`, with the xmm saves above the callee's 32-byte shadow
space.

**mir-gen-aarch64.c, `va_start` on Apple** (Dec/2026).  On Apple every variadic argument goes on the
stack, after the named ones that didn't fit in the 8 registers.  `va_start` pointed the `va_list` at the
start of the stack arguments, so with named arguments on the stack the first `va_arg` read the first of
those instead of the first variadic one.  The other AAPCS64 targets already add `mem_size` (the named
stack arguments' size) to `__stack`; now Apple does too.  Found by c2m's `va-struct-args.c` (7 structs
passed by reference and 6 ints, then `...`: it got `2` for `44`).

**stb_sprintf.h, `INT_MIN`**.  `n64 = -i64` (and `-i`) overflows for the minimum value,
undefined behaviour that gcc `-O2` turned into a wrong result; `0 - (stbsp__uint64)i64` is the same value
without it.

**stb_sprintf.h, `nan` and `inf`**.  C's printf spells them `nan`, `inf`, `NAN`, `INF`; stb
writes `NaN` and `Inf`, and a NaN's sign bit (x86's default NaN is negative, ARM's positive) printed
`-nan` on one and `nan` on the other.  This one stays ours: it is what C prints, not a bug in stb.

## Pull request 1 (sent): vnmakarov/mir, Windows lazy generation

**Title:** x86-64 Windows: fix the lazy-generation wrapper (patch offsets, stack alignment)

**Body:**

> With lazy generation (`MIR_set_lazy_gen_interface`), every function's first call goes through the
> stub made by `_MIR_get_wrapper`, then `_MIR_get_wrapper_end`.  On Windows both were wrong:
>
> 1. `_MIR_get_wrapper`'s Windows pattern starts with two 5-byte `mov`s (saving rcx and rdx), but the
>    offsets where the called function, the context and the hook address are patched in (2, 12, 22, 31)
>    were those of a pattern without them: the addresses overwrote the instructions, and the first call
>    of every lazily generated function crashed.  Now 12, 22, 32, 41.
> 2. `_MIR_get_wrapper_end` reserved `(rsp & 15) + 0x28` bytes, leaving rsp 8 bytes off the 16-byte
>    alignment Win64 requires at a call: the hook (MSVC-compiled code) crashed on aligned SSE spills.
>    It also saved xmm0-xmm3 at 0x0-0x18(%rsp), inside the callee's 32-byte shadow space, where the hook
>    may write.  Now `+ 0x40`, with the xmm saves at 0x20-0x38.
>
> Found by C², which runs its suites lazily on Windows (`c2 -lazy`); Linux and macOS are unchanged.

**The changed code** (Windows branches only; the old values are in the comments):

```c
/* _MIR_get_wrapper, #else (Windows) */
  size_t call_func_offset = 12, ctx_offset = 22, hook_offset = 32, rel32_offset = 41;   /* were 2, 12, 22, 31 */

/* _MIR_get_wrapper_end, #else (Windows): wrap_end[] from `and $0xf,%rax` to the call */
    0x48, 0x83, 0xe0, 0x0f,             /*and    $0xf,%rax */
    0x48, 0x05, 0x40, 0,    0,    0,    /*add    $0x40,%rax          -- was $0x28 */
    0x48, 0x29, 0xc4,                   /*sub    %rax,%rsp -- aligned now */
    0x66, 0x0f, 0xd6, 0x44, 0x24, 0x20, /*movq   %xmm0,0x20(%rsp)    -- the four saves were at 0x0..0x18 */
    0x66, 0x0f, 0xd6, 0x4c, 0x24, 0x28, /*movq   %xmm1,0x28(%rsp) */
    0x66, 0x0f, 0xd6, 0x54, 0x24, 0x30, /*movq   %xmm2,0x30(%rsp) */
    0x66, 0x0f, 0xd6, 0x5c, 0x24, 0x38, /*movq   %xmm3,0x38(%rsp) */
    0x41, 0xff, 0xd2,                   /*callq  *%r10              */
    0x49, 0x89, 0xc2,                   /*mov    %rax,%r10          */
    0xf3, 0x0f, 0x7e, 0x44, 0x24, 0x20, /*movq 0x20(%rsp),%xmm0     -- and the four loads */
    0xf3, 0x0f, 0x7e, 0x4c, 0x24, 0x28, /*movq 0x28(%rsp),%xmm1*/
    0xf3, 0x0f, 0x7e, 0x54, 0x24, 0x30, /*movq 0x30(%rsp),%xmm2*/
    0xf3, 0x0f, 0x7e, 0x5c, 0x24, 0x38, /*movq 0x38(%rsp),%xmm3*/
```

The exact diff against the vendored commit: `git diff <the commit that vendored MIR> -- 3rd/mir-x86_64.c`.

## Pull request 2 (to send): vnmakarov/mir, Apple va_start

**Title:** aarch64 (Apple): va_start must skip the named args passed on the stack

**Body:**

> On Apple's arm64 ABI all variadic arguments are passed on the stack, after any named arguments that
> did not fit in registers.  `va_start` set the `va_list` to the start of the incoming stack arguments
> (`mem64[fp + 16]`), so when named arguments spill to the stack, `va_arg` returns those first.  The
> non-Apple path already adds `mem_size` (the size of the named stack arguments) for `__stack`; this
> does the same for Apple's `char *` va_list.
>
> Reproducer: `va-struct-args.c` (attached; `mem_structs`: seven 17-byte structs passed by reference,
> six ints, then `...`), which returned 3 on macOS arm64 before and passes now.  Linux aarch64 and
> x86-64 are unchanged.

**Diff:**

```diff
--- a/mir-gen-aarch64.c
+++ b/mir-gen-aarch64.c
@@ -1007,6 +1007,10 @@
       gen_mov (gen_ctx, insn, MIR_MOV, prev_sp_op,
                _MIR_new_var_mem_op (ctx, MIR_T_I64, 16, FP_HARD_REG, MIR_NON_VAR, 1));
 #if defined(__APPLE__)
+      /* va_list = prev_sp + mem_size: the variadic args follow the named ones passed on the stack
+         (all of them once the 8 registers are taken), not the start of the stack args */
+      new_insn = MIR_new_insn (ctx, MIR_ADD, prev_sp_op, prev_sp_op, MIR_new_int_op (ctx, mem_size));
+      gen_add_insn_before (gen_ctx, insn, new_insn);
       gen_mov (gen_ctx, insn, MIR_MOV,
                _MIR_new_var_mem_op (ctx, MIR_T_I64, 0, va_reg, MIR_NON_VAR, 1), prev_sp_op);
 #else
```

## Issue 3 (to send): peterigz/zloc, the bit scans on other compilers

**Title:** zloc__scan_reverse / zloc__scan_forward missing outside MSVC x86/x64, gcc x86 and clang

**Body:**

> zloc.h defines `zloc__scan_reverse` and `zloc__scan_forward` only in its two compiler branches: MSVC on
> x86/x64, and gcc (4.8+) on x86/x64 or clang.  Every other compiler falls into the `#else`, which has
> `zloc__count_bits` only, so the implementation doesn't compile: gcc on ARM64 Linux, MSVC on ARM64,
> TCC, and others (found compiling zloc with C², github.com/r-lyeh/c2, which works around it by defining
> the two functions before including zloc.h).
>
> The patch below adds portable versions to the `#else`, and, when `ZLOC_THREAD_SAFE` is on, C11
> `<stdatomic.h>` versions of `zloc__compare_and_exchange` and `zloc__store_release`.  The existing
> branches are unchanged.  Tested: a pool initialized, a block allocated and freed, compiled as the
> `#else` branch.

**Diff:**

```diff
--- a/zloc.h
+++ b/zloc.h
@@ -324,6 +324,7 @@
 	__atomic_store_n(target, value, __ATOMIC_RELEASE);
 }
 #else
+/* Any other compiler or architecture (gcc on ARM64, MSVC on ARM64, TCC...): portable versions. */
 
 static inline unsigned int zloc__count_bits(unsigned int n) {
 	unsigned int count = 0;
@@ -334,6 +335,33 @@
 	return count;
 }
 
+static inline int zloc__scan_reverse(zloc_size bitmap)
+{
+	int index = -1;
+	while (bitmap) { bitmap >>= 1; index++; }
+	return index;
+}
+
+static inline int zloc__scan_forward(zloc_size bitmap)
+{
+	int index = 0;
+	if (bitmap == 0) return -1;
+	while (!(bitmap & 1)) { bitmap >>= 1; index++; }
+	return index;
+}
+
+#if defined(ZLOC_THREAD_SAFE) && defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L && !defined(__STDC_NO_ATOMICS__)
+#include <stdatomic.h>
+static inline zloc_thread_access zloc__compare_and_exchange(volatile zloc_thread_access* target, zloc_thread_access value, zloc_thread_access original) {
+	atomic_compare_exchange_strong((_Atomic zloc_thread_access *)target, &original, value);
+	return original;
+}
+
+static inline void zloc__store_release(volatile zloc_thread_access *target, zloc_thread_access value) {
+	atomic_store_explicit((_Atomic zloc_thread_access *)target, value, memory_order_release);
+}
+#endif
+
 #endif
 
 ZLOC_API zloc_allocator *zloc_InitialiseAllocator(void *memory);
```
