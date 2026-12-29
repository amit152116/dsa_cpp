#pragma once

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string_view>
#include <vector>

#if defined(_OPENMP) && __has_include(<omp.h>)
#include <omp.h>
#endif

// -----------------------------------------------------------------------------
// Self-checks
// -----------------------------------------------------------------------------
// Usage:
//     void self_check() {
//         check_equal(max_sum({1, 2, 3}), 6, "all positive");
//     }
//
//     void demo() { print(max_sum({1, 2, 3})); }
//
//     auto main(int argc, char* argv[]) -> int {
//         return run_module(argc, argv, demo, self_check);
//     }
// -----------------------------------------------------------------------------
inline int g_failed_checks = 0;

// Prints both values to stderr if they differ. Returns true if they are equal.
template <typename Actual, typename Expected>
auto check_equal(const Actual& actual, const Expected& expected,
                 std::string_view name) -> bool {
    if (actual == expected) { return true; }
    g_failed_checks++;
    fmt::print(stderr, "\nCheck failed: {}\n  actual:   {}\n  expected: {}\n",
               name, actual, expected);
    return false;
}

// Exit code for main()
inline auto check_result() -> int { return g_failed_checks == 0 ? 0 : 1; }

// The body of main() in every library test in tests/
inline auto run_tests(void (*self_check)()) -> int {
    // _GLIBCXX_PARALLEL would start a full thread team even for tiny arrays,
    // which makes checks with many small inputs very slow
#if defined(_OPENMP) && __has_include(<omp.h>)
    omp_set_num_threads(1);
#endif
    self_check();
    return check_result();
}

// The body of main() in every module: runs the demo, then the self-check.
// With the argument --check, which ctest passes, it runs only the self-check.
// Returns 1 if a check failed.
inline auto run_module(int argc, char* argv[], void (*demo)(),
                       void (*self_check)()) -> int {
    bool only_check = argc > 1 && std::string_view(argv[1]) == "--check";
    if (!only_check) { demo(); }
    return run_tests(self_check);
}

// Self-check for sorting functions: runs sort_function on edge cases and random
// arrays with values in [min, max] and compares the result with std::sort.
// Stops at the first failing input.
template <typename SortFunction>
auto sorts_correctly(SortFunction sort_function, int min = INT32_MIN,
                     int max = INT32_MAX) -> bool {
    std::vector<std::vector<int>> inputs = {
        {},
        {max},
        {max, min},
        {min, max},
        {max, min, max, min, min}
    };

    std::mt19937 generator(42);
    for (int size = 1; size <= 100; size++) {
        // Every other array has at most 4 distinct values, to test duplicates
        int top = size % 2 == 0 ? max : std::min(max, min + 3);
        std::uniform_int_distribution<int> distribution(min, top);
        std::vector<int> arr(size);
        for (auto& num : arr) {
            num = distribution(generator);
        }
        inputs.push_back(arr);
    }

    auto sorted = inputs.back();
    std::sort(sorted.begin(), sorted.end());
    inputs.push_back(sorted);
    inputs.emplace_back(sorted.rbegin(), sorted.rend());

    for (const auto& input : inputs) {
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        auto actual = input;
        sort_function(actual);
        if (!check_equal(actual, expected, fmt::format("sorting {}", input))) {
            return false;
        }
    }
    return true;
}
