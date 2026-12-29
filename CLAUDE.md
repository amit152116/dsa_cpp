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
- `./r <name>` builds and runs one module (case-insensitive, part of a name is enough). `-t` self-check, `-w` watch, `-f` Release in `build/release`, `-s` ASan and UBSan in `build/asan`, `-n Topic/Name` creates a module with the standard layout (`-n Name` fills an empty planned one). When input is not a terminal, an ambiguous name is an error.
- `cbuild` is the user's own wrapper: `cbuild -b Debug -t ParallelSort`. Useful flags: `-s asan|tsan|ubsan`, `--bench`.
- Tests are self-checks. `run_module()` runs a module's demo and then its self-check, and returns non-zero if a check failed. `ctest` passes `--check`, which skips the demo. After building, run `ctest --test-dir build` (one module: add `-R MergeSort`). All written modules have one except `Endianness` and `MemoryAddress`, which only print; stubs have none.
- Layout of a module, in this order: header comment above the includes (what it does, `Idea:`, `Time:`, `Space:`), the algorithm (returns results, prints nothing), `self_check()`, `demo()`, and a `main` that only calls `return run_module(argc, argv, demo, self_check);` from `utils/check.hpp`. Compare with `check_equal()`, preferably against a brute-force version on random inputs (sorts use `sorts_correctly()`). CMake registers every module that includes `utils/check.hpp` as a test, so `CMakeLists.txt` needs no edit. Do not split a module into `.hpp` and `.cpp` for testing: one file per algorithm is intended.

## Architecture

- `modules/<Topic>/*.cpp`: every `.cpp` is globbed into its own executable, so each needs its own `main`, and adding a file needs no CMake edit. File names must be unique across all topics, because they become target names. Use PascalCase.
- `tests/*.cpp`: tests of the library in `lib/`, for example `TraceTest.cpp` for `utils/trace.hpp`. A module contains only its algorithm, its self-check and its demo; never put library tests there. Each test is its own executable and `ctest` test, has no demo, and its `main` only calls `return run_tests(self_check);`. Run one with `./r -t TraceTest`. Code that must not compile goes in `tests/compile_errors/`, with one `add_compile_test()` per case in `CMakeLists.txt`.
- Code shared between modules goes in a header (e.g. `modules/DataStructures/DisjointSet.hpp`), never a second `.cpp`.
- `lib/`: header-only library `utils` (CMake `INTERFACE` target), linked into every module. Mark non-template functions in its headers `inline`.
  - `utils/logger.hpp`: all modules use it for output instead of `cout`. In a class that has its own `print` or `put` member, call `::print` or `::put`. `print(...)` joins with spaces and adds a newline, `put(...)` adds nothing, `printfmt("{:>5}", x)` takes a format string, `flush()`. `debug`, `info`, `warn`, `error`, `fatal` add level and time; `warn` and above go to stderr. Read input with it too, not with `cin`: `input<int>("Size: ")`, `input_to(x, y)`, `input_vector<int>(n)`, `input_line()`. Never call `sync_with_stdio(false)`: it breaks the order when mixed with `cin` or `cout`. Only the public functions are in this file; internals are in `utils/detail/logger_impl.hpp`, which modules must not include.
  - `utils/benchmark.hpp`: RAII `Benchmark` timer that reports on destruction; `elapsed()` reads it early.
  - `utils/check.hpp`: self-checks, `run_module()`, `check_equal(actual, expected, name)`, `sorts_correctly()`.
  - `utils/graph.hpp`: `Graph` and `WeightedGraph` adjacency lists, `directed_graph(n, edges)`, `undirected_graph(n, edges)`, `print_graph()`, and `random_edges()` and `reachability()` for self-checks. Use it for new graph modules.
  - `utils/tree.hpp`: `display()` draws a tree with the root on top (sideways if it is wider than the terminal), `tree_to_string()` returns the drawing. For any node with `val`, `left` and `right`. Internals are in `utils/detail/tree_impl.hpp`, which modules must not include.
  - `utils/pool.hpp`: `Pool<Node>` owns the nodes of lists, trees and graphs. Use `pool.make(...)` instead of `new`, plain `Node*` as links, and no `delete`. Functions that create nodes take the pool as their first parameter. Use `unique_ptr` where every node has one owner (see `Trie`). `Stack`, `Queue`, `HashMap` and `HashTable` use `new` and `delete` on purpose, to show it.
  - `utils/trace.hpp`: `replay(input, [](auto& arr) { quick_sort(arr, ...); })` in `demo()` steps through an array algorithm; `record()` returns the steps without showing them, `traces_correctly()` is the self-check for traced sorts. The algorithm must be a template on the element type: write `T pivot`, not `int pivot`, and unqualified `swap`. It must not resize the array or swap it with a second buffer. Use at most about 30 elements. Internals are in `utils/detail/trace_impl.hpp`, which modules must not include.
  - `utils/recursion.hpp`: `TRACE_CALL(n);` as the first line of a recursive function records its calls, and `return TRACE_RETURN(x);` also shows the result (optional). `replay_calls([] { fib(4); })` in `demo()` steps through the call tree; `record_calls()` returns it without showing it. List every argument that changes the result, or the mark "repeated" is wrong. More than 10,000 calls are an error. Internals are in `utils/detail/recursion_impl.hpp`, which modules must not include.
  - `utils/dp_table.hpp`: `Table<int> dp(n, start)` and `Table2D<int> dp(rows, columns, start)` replace a `vector` as a DP table; the formulas stay the same. `replay_table([] { solve(...); })` in `demo()` steps through the writes and marks the cells each value came from; `record_table()` returns the steps without showing them. Keep values in `auto`, not `int`, and use `.value` for the plain number. Create the table inside the recorded function and pass it by reference. A `Table` is several times slower than a `vector`, so do not time algorithms with it. Internals are in `utils/detail/dp_table_impl.hpp`, which modules must not include.
  - `utils/grid.hpp`: path searches on a map written as text, `Grid grid({"S.#", "..G"})`. The algorithm takes `const Grid&`, returns `vector<Position>` (empty if there is no path) and keeps its own queue. `grid.neighbors(cell)` records a visit, so call it once per visited cell, and call `grid.open(next, cost, estimate)` where a cell is pushed (cost and estimate are optional). `CellMap<int> cost(grid, INT_MAX)` holds one value per cell. `replay_search(grid, bfs)` in `demo()` steps through the visits; `record_search()` returns them without showing them. Use `path_cost()` and `random_grid()` in self-checks. Moves go up, right, down and left only. Internals are in `utils/detail/grid_impl.hpp`, which modules must not include.
  - `utils/memory_map.hpp`: draws the bytes of objects. `MemoryMap map; map.add(FIELDS(order, side, price)); print(map.text());` shows fields, values and padding (1 to 16 fields, list all of them). `map.add("name", object)` works for any object, and `map.add_array("name", pointer, size, capacity)` for its heap memory. Listed pointers show `->`; `maybe ->` is a guess from the bytes. Everything is copied when it is added; use a new `MemoryMap` for every moment. Internals are in `utils/detail/memory_map_impl.hpp`, which modules must not include.
  - `utils/player.hpp`: `play(steps, render)` steps through text frames with the keyboard. If input or output is not a terminal, it prints only the last frame. Internals are in `utils/detail/player_impl.hpp`, which modules must not include.
  - `utils/randomNumbers.hpp`: random input generation, and reading/writing `random_numbers.txt` in the current directory.
- `_GLIBCXX_PARALLEL` is defined globally, so `std::sort` and other standard algorithms may run in parallel. Account for this when benchmarking against them.
