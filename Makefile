# C² on Linux and macOS, and on Windows with mingw's gcc: the counterpart of make.bat.
#   make          build ./c2, unoptimized with debug symbols (-O0 -g; MIR objects are cached in .build/)
#   make release  build ./c2, optimized without debug symbols (-O2)
#   make clang    build with clang; make clang release, or release clang
#   make example  build and run ./c2_example, the embedding example (example.c, with c2.h's C2_IMPLEMENTATION)
#   make tour     walk through tour/ (one C² feature each): every demo shown and run; Enter, b(ack), q(uit)
#   make test     run tests/test.py      make test ARGS="c2 c2-abi"   make test ARGS="-v -k NAME"
#   make bench    run tests/bench.py against cc, cc/clang -O2 when found   make bench ARGS=fib
#                 (with perf, in instructions too)
#   make fuzz     tests/fuzz.py: random programs, c2 against cc   make fuzz ARGS="--time 600"
#   make tidy     remove build products (or: make clean)

CC     ?= cc
CFLAGS ?= -O0 -g
ifneq ($(filter release,$(MAKECMDGOALS)),)        # make release [clang]
CFLAGS := -O2
endif
ifneq ($(filter clang,$(MAKECMDGOALS)),)          # make clang [release]
CC := clang
endif
PYTHON ?= python3
ARGS   ?=

# MIR: NDEBUG turns off its internal checks (one fails on valid code); gcc miscompiles mir.c
# without -fno-tree-sra, as MIR's own build notes.  clang needs neither the flag nor accepts it.
IS_CLANG := $(findstring clang,$(shell $(CC) --version 2>/dev/null))
MIRFLAGS := $(CFLAGS) -DNDEBUG -fsigned-char $(if $(IS_CLANG),,-fno-tree-sra -Wno-abi)
LIBS     := -lm $(if $(filter Darwin,$(shell uname -s)),,-ldl -lpthread)
ifeq ($(OS),Windows_NT)                           # mingw (MSYS2's too).  With cl: make.bat
ifeq ($(findstring cygwin,$(shell $(CC) -dumpmachine)),)
LIBS     := -lm -ladvapi32 -static -Wl,--stack,8388608
endif
endif
OBJ      := .build/$(notdir $(CC))$(if $(filter release,$(MAKECMDGOALS)),-release)
MIR_SRC  := $(wildcard 3rd/*.c 3rd/*.h)
# switching between debug, release and compilers rebuilds ./c2: .build/config changes with them
CONFIG   := $(CC) $(CFLAGS)
$(shell mkdir -p .build; [ "`cat .build/config 2>/dev/null`" = "$(CONFIG)" ] || echo "$(CONFIG)" > .build/config)

all: c2

c2: c2.c c2.h $(OBJ)/mir.o $(OBJ)/mir-gen.o $(OBJ)/rpmalloc.o .build/config
	$(CC) $(CFLAGS) -DNDEBUG -DC2_RPMALLOC -o $@ c2.c $(OBJ)/mir.o $(OBJ)/mir-gen.o $(OBJ)/rpmalloc.o $(LIBS)

# rpmalloc, for c2 -rpmalloc (always optimized)
$(OBJ)/rpmalloc.o: 3rd/c2-rpmalloc.c 3rd/rpmalloc/rpmalloc.c 3rd/rpmalloc/rpmalloc.h
	@mkdir -p $(OBJ)
	$(CC) -O2 -DNDEBUG -c -o $@ $<

c2_example: example.c c2.h $(OBJ)/mir.o $(OBJ)/mir-gen.o
	$(CC) $(CFLAGS) -DNDEBUG -o $@ example.c $(OBJ)/mir.o $(OBJ)/mir-gen.o $(LIBS)
example: c2_example
	./c2_example

tour: c2
	@set -- tour/[0-9][0-9]_*; n=$$#; i=1; while [ $$i -le $$n ]; do eval f=\$${$$i}; clear 2>/dev/null; \
	  printf '// %s (%d/%d)\n// ---\n' $$f $$i $$n; cat $$f; echo; ./c2 $$f || true; echo; \
	  printf '[Enter] next, [b] back, [q] quit: '; k=q; { read k < /dev/tty; } 2>/dev/null; \
	  case "$$k" in b|B) [ $$i -gt 1 ] && i=$$((i - 1));; q|Q) break;; *) i=$$((i + 1));; esac; done

$(OBJ)/%.o: 3rd/%.c $(MIR_SRC)
	@mkdir -p $(OBJ)
	$(CC) $(MIRFLAGS) -c -o $@ $<

clang release: c2
	@true

test: c2
	$(PYTHON) tests/test.py $(ARGS)

BENCH_CC := $(if $(shell command -v cc),--cc "cc=cc -w -o {exe} {src} -lm" --cc "cc -O1=cc -O1 -w -o {exe} {src} -lm" --cc "cc -O2=cc -O2 -w -o {exe} {src} -lm" --cc "cc -O3=cc -O3 -w -o {exe} {src} -lm") \
            $(if $(IS_CLANG),,$(if $(shell command -v clang),--cc "clang -O2=clang -O2 -w -o {exe} {src} -lm"))
bench: c2
	$(PYTHON) tests/bench.py $(BENCH_CC) $(ARGS)

fuzz: c2
	$(PYTHON) tests/fuzz.py $(ARGS)

tidy clean:
	rm -rf .build .build-clang c2 c2_example

.PHONY: all clang release example tour test bench fuzz tidy clean
