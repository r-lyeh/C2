# The C² tour

One feature per file, in a few lines each, in teaching order: every demo uses only what the earlier ones
showed, plus one new idea, and related ideas sit next to each other.  Read them in order preferrably.

`make test c2-tour` verifies them all.

`make tour` runs them one after another, which is roughly equivalent to:

    if exist ..\c2.exe for %i in (??_*) do type %i && ..\c2 %i && pause        && rem Windows
    for f in [0-9][0-9]_*; do cat $f; ../c2 $f; read; done                             ## Linux, macOS
