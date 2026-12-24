#!/bin/sh
# The optimizer's own check: a c2 built with -DC2_CHECK_IR compiles every test and benchmark; after each pass it looks
# whether the code is still well formed (c2.h: ir_check); but for 092_enum_bitfield, which reads an unset struct.
#    sh tests/check_ir.sh
# A program the optimizer breaks: C2_PASSES=100 ./c2check prog.c runs the first 100 passes only, and names the 100th.
cd "$(dirname "$0")/.." || exit 1
${CC:-cc} -O1 -w -DNDEBUG -DC2_CHECK_IR -I. -I3rd c2.c 3rd/mir.c 3rd/mir-gen.c -o c2check -lm -ldl -lpthread 2>/dev/null || exit 1
n=0; bad=0
for f in $(find tests tour -name '*.c' -o -name '*.c2' | grep -v 'errors\|092_enum_bitfield' | sort); do
    n=$((n + 1))
    m=$(cd "$(dirname "$f")" && timeout 60 "$OLDPWD/c2check" -I. -S "$(basename "$f")" 2>&1 >/dev/null </dev/null | grep 'internal:' | head -1)
    [ -z "$m" ] || { bad=$((bad + 1)); echo "$f: $m"; }
done
echo "$n programs, $bad with a problem"
[ $bad = 0 ]
