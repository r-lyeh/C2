# Local changes to 3rd/, and what went upstream

Every change we make to vendored code is marked `C²:` in the code and listed here, with whether it has
been sent upstream.  When updating a library, keep these unless upstream has the fix.

| File | Change | Upstream |
|---|---|---|
| `mir.c` | the scanner's "numeric constant out of range" only for an overflow, not a subnormal float | ready: pull request 4 below |
| `mir.h`, `mir.c`, `mir-interp.c`, `mir-gen-*.c` (all five targets) | `fsqrt` / `dsqrt`, square roots in one instruction | ready: pull request 5 below |
| `mir.c`, `mir-gen.c` | build guards at the top (NDEBUG, gcc's `no-tree-sra`, char signed), `return NULL` after an assert | ours: c2's build |
| `mir-x86_64.c` | Windows lazy-generation stub: address offsets, and stack alignment at the hook call | upstream since Dec/2026 (ccdb2e4): ours dropped |
| `mir-gen-aarch64.c` | Apple `va_start` skips the named arguments passed on the stack | upstream since Dec/2026 (b61570d): ours dropped |
| `stb_sprintf.h` | `INT_MIN` / `LLONG_MIN` negated as unsigned (signed overflow, miscompiled at `-O2`) | not yet: worth sending (nothings/stb) |
| `stb_sprintf.h` | `nan` / `inf` (and `NAN` / `INF` for `%E` `%G`), a NaN without its sign | ours: C's spelling where stb prints `NaN` / `Inf` on purpose |
| `minicoro.h` | none: v0.2.0 as released | |
| `zloc.h` | none (C² supplies the missing functions in `runtime/tlsf.c2`) | not yet: issue 3 below (peterigz/zloc) |

MIR took both earlier patches in Dec/2026 (MIR updated to 61e3b7e then); the one left is written
out in full here.  `git log --oneline -- 3rd/` lists every commit that touched
these files, should an unmarked change ever be suspected.

## The details

**mir.c, numeric constants** (Dec/2026).  MIR's text scanner (since 39cb155) reports "numeric constant
out of range" whenever `strtof` / `strtod` / `strtold` set `errno`, but they set `ERANGE` for a subnormal
result too (glibc), so a valid `9.9999461e-41f` (FLT_TRUE_MIN-range, c2's tests/c2/mathf.c2) was refused.
Now only an overflow (±HUGE_VAL*) is; integers are unchanged.

**stb_sprintf.h, `INT_MIN`**.  `n64 = -i64` (and `-i`) overflows for the minimum value,
undefined behaviour that gcc `-O2` turned into a wrong result; `0 - (stbsp__uint64)i64` is the same value
without it.

**stb_sprintf.h, `nan` and `inf`**.  C's printf spells them `nan`, `inf`, `NAN`, `INF`; stb
writes `NaN` and `Inf`, and a NaN's sign bit (x86's default NaN is negative, ARM's positive) printed
`-nan` on one and `nan` on the other.  This one stays ours: it is what C prints, not a bug in stb.

## Pull requests 4 and 5 (ready to send): vnmakarov/mir

Both as patches on upstream's master (61e3b7e), each with a test, in `3rd/mir-patches/`:

- `0001-scan-accept-subnormal-floating-constants.patch`: the scanner's "numeric constant out of range"
  only for an overflow.  mir-tests/scan-number-test.c: subnormal and underflowing constants scan, float
  and double overflows are still errors (3 of its checks fail without the fix).
- `0002-Add-FSQRT-and-DSQRT.patch`: the instructions on all five targets (x86_64, aarch64, ppc64, riscv64,
  s390x), the interpreter, mir2c, MIR.md, and c-tests/mir/sqrt.mir (exact results, the same register in
  and out, a NaN for a negative argument).  Run on x86_64 (`-ei`, `-eg` at `-O0`/`-O3`, `-el`, `-eb`,
  mir2c's C); the other targets' encodings checked against llvm-mc's, not run.

To send: fork vnmakarov/mir, `git am 3rd/mir-patches/000N-*.patch` on a branch each, push, open the pull
request with the commit message as its description.  They're independent (either applies alone).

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
