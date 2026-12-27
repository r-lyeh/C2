C++ programs, and the same ones written in C², to compare them with g++:

    python3 tests/bench.py tests/benchmarks-cpp --c2m "" --cc "g++ -O2=g++ -O2 -w -o {exe} {src}"

`NAME.cpp` is what g++ compiles, `NAME.c2` what C² runs: the same steps on `array(T)`, `map(K, V)` and `string` where the C++ has
`std::vector`, a hash map and `std::string`. Both have to print `NAME.expect`. The C++ is from, thank you:

* `ary3`, `hash`, `hash2`, `moments`, `strcat`, `wordfreq`: the C++ half of Doug Bagley's Great Computer Language Shootout, by Bill Lear,
  Tamás Benkő and others, from [LLVM's test-suite](https://github.com/llvm/llvm-test-suite) (`SingleSource/Benchmarks/Shootout-C++`, at 3459fcc). Changed:
  `wordfreq` counts in an `unordered_map<string, int>` (its `map<char const *, int>` compared addresses, and never found a word twice) and reads a file
  n times; `moments` prints its variance with 2 decimals
* `brainfuck`, `primes`: [kostya/benchmarks](https://github.com/kostya/benchmarks) by Konstantin Makarchev (MIT license, at 83852b2), without their timer
* `nsieve`: [Programming-Language-Benchmarks](https://github.com/hanabi1224/Programming-Language-Benchmarks) by hanabi1224 (MIT license), after Paul Kitchin's
