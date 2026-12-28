# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Personal C++20 repo for learning and implementing algorithms and data structures, and for experimenting with any programming topic. Stubs and one-off demos are normal here.

## Commands

Requires `fmt`, `TBB` and `OpenMP` installed on the system.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug    # configure (Release for timing)
cmake --build build --target ParallelSort       # build one module
./build/bin/ParallelSort                        # run it
cmake --build build -j8                         # build everything
clang-format -i path/to/File.cpp
```

- Target name is the source file name without extension.
- `-DENABLE_WARNINGS=ON` adds `-Wall -Wextra -Wpedantic`, plus `-Werror` in Debug.
- `cbuild` is the user's own wrapper: `cbuild -b Debug -t ParallelSort`. Useful flags: `-s asan|tsan|ubsan`, `--bench`.
- `make debug target=ParallelSort`, then `make run target=ParallelSort`. The `Makefile` wraps `cbuild` through `~/.dotfiles/scripts/bin/cmake.mk`, so it only works on the user's machine. Extra flags: `cmake="-DX=ON"`, `cxx="-g"`. `make bench` runs `format` first, which rewrites every C++ and CMake file in the repo. The `cross-*` targets fail: `cbuild` has no cross-compilation support.
- Tests are self-checks: a module's `main` runs its demo, then returns non-zero if its results are wrong. After building, run `ctest --test-dir build` (one module: add `-R MergeSort`). All topics have them except `Bit Manipulation`, `Codechef`, `Design`, `Misc` and `Problems`; stubs have none. `ctest` passes `--check`: a module whose demo waits for input or runs long checks itself first and then returns if it gets that argument (see `ReverseNumber`).
- To add a self-check: put the algorithm in a function in the same `.cpp`, check it at the end of `main` with `check_equal()` and `return check_result();` from `utils/check.hpp` (sorts use `sorts_correctly()`), preferably against a brute-force version on random inputs. CMake registers every module that includes `utils/check.hpp` as a test, so `CMakeLists.txt` needs no edit. Do not split a module into `.hpp` and `.cpp` for testing: one file per algorithm is intended.

## Architecture

- `modules/<Topic>/*.cpp`: every `.cpp` is globbed into its own executable, so each needs its own `main`, and adding a file needs no CMake edit. File names must be unique across all topics, because they become target names. Use PascalCase.
- Code shared between modules goes in a header (e.g. `modules/Data Structure/DisjointSet.hpp`), never a second `.cpp`.
- Some topic directories contain spaces (`Data Structure`, `Dynamic Programming`, `Bit Manipulation`): quote paths.
- `lib/`: header-only library `utils` (CMake `INTERFACE` target), linked into every module. Mark non-template functions in its headers `inline`.
  - `utils/logger.hpp`: all modules use it for output instead of `cout`. In a class that has its own `print` or `put` member, call `::print` or `::put`. `print(...)` joins with spaces and adds a newline, `put(...)` adds nothing, `printfmt("{:>5}", x)` takes a format string, `flush()`. `debug`, `info`, `warn`, `error`, `fatal` add level and time; `warn` and above go to stderr. Read input with it too, not with `cin`: `input<int>("Size: ")`, `input_to(x, y)`, `input_vector<int>(n)`, `input_line()`. Never call `sync_with_stdio(false)`: it breaks the order when mixed with `cin` or `cout`. Only the public functions are in this file; internals are in `utils/detail/logger_impl.hpp`, which modules must not include.
  - `utils/benchmark.hpp`: RAII `Benchmark` timer that reports on destruction; `elapsed()` reads it early.
  - `utils/check.hpp`: self-checks, `check_equal(actual, expected, name)`, `check_result()`, `sorts_correctly()`.
  - `utils/graph.hpp`: `Graph` and `WeightedGraph` adjacency lists, `directed_graph(n, edges)`, `undirected_graph(n, edges)`, `print_graph()`, and `random_edges()` and `reachability()` for self-checks. Use it for new graph modules.
  - `utils/tree.hpp`: `display()` and `delete_tree()` for any node with `val`, `left` and `right`.
  - `utils/randomNumbers.hpp`: random input generation, and reading/writing `random_numbers.txt` in the current directory.
- `_GLIBCXX_PARALLEL` is defined globally, so `std::sort` and other standard algorithms may run in parallel. Account for this when benchmarking against them.
