#!/bin/sh
# tests/wasm.py with Ubuntu 24.04's emscripten (3.1.6: apt-get install emscripten) and a newer Node: its emcc passes Node a
# flag that later versions dropped, and its cache is read-only.  CI's wasm job; by hand: sh tests/wasm_ci.sh [wasm.py's arguments]
set -e
dir=${WASM_CI_DIR:-/tmp/c2-wasm-ci}
mkdir -p "$dir/cache"
node=$(command -v node); m64=--experimental-wasm-memory64
"$node" $m64 -e 0 2>/dev/null || m64=                       # (Node 24: always on, no such flag)
cat > "$dir/node" <<END
#!/bin/bash
a=(); for x in "\$@"; do [ "\$x" = --experimental-wasm-bigint ] || a+=("\$x"); done
exec "$node" --no-experimental-fetch $m64 "\${a[@]}"
END
cat > "$dir/config.py" <<END
EMSCRIPTEN_ROOT = '/usr/share/emscripten'
LLVM_ROOT = '/usr/bin'
BINARYEN_ROOT = '/usr'
NODE_JS = '$dir/node'
JAVA = 'java'
LLVM_ADD_VERSION = '15'
CLANG_ADD_VERSION = '15'
FROZEN_CACHE = False
END
cat > "$dir/emcc" <<END
#!/bin/sh
export EM_CONFIG="$dir/config.py" EM_CACHE="$dir/cache"
exec /usr/bin/python3 /usr/share/emscripten/emcc.py "\$@"
END
chmod +x "$dir/node" "$dir/emcc"
echo 'int main(void) { return 0; }' > "$dir/a.c"
"$dir/emcc" -sMEMORY64=1 "$dir/a.c" -o "$dir/a.js"      # (the C library for 64 bits, compiled once)
EMCC="$dir/emcc" NODE="$dir/node" /usr/bin/python3 "$(dirname "$0")/wasm.py" "$@"
