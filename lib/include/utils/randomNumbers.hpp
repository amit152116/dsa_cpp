#pragma once

#include "benchmark.hpp"

#include "bits/stdc++.h"
#include <cstdint>

constexpr int kMax = INT32_MAX;
constexpr std::string_view kFilename = "random_numbers.txt";

inline auto generate_random_nums(int n, int seed = 0, int max = kMax,
                                 int min = 0) -> std::vector<int> {
    std::vector<int> arr(n);
    {
        Benchmark bench("Generate Random Numbers");

        // If seed == 0, use random_device for "true random"
        // Otherwise, use the provided seed for reproducibility
        std::mt19937 generator(seed == 0 ? std::random_device{}() : seed);

        std::uniform_int_distribution<int> distribution(min, max);

        for (int i = 0; i < n; ++i) {
            arr[i] = distribution(generator);
        }
    }

    return arr;
}

inline void write_numbers_to_file(
    const std::vector<int>& numbers,
    const std::string_view& filename = kFilename) {
    std::ofstream out((std::string(filename)));

    if (out.is_open()) {
        for (const auto& num : numbers) {
            out << num << "\n";
        }
        out.close();
    } else {
        std::cerr << "Unable to open file for writing." << '\n';
    }
}

inline auto read_numbers_from_file(const std::string_view& filename = kFilename)
    -> std::vector<int> {
    std::ifstream in((std::string(filename)));
    std::vector<int> numbers;
    int number = 0;

    if (in.is_open()) {
        while (in >> number) {
            numbers.push_back(number);
        }
        in.close();
    } else {
        std::cerr << "Unable to open file for reading." << '\n';
    }

    return numbers;
}

// Self-check for sorting functions: runs sort_function on edge cases and random
// arrays with values in [min, max] and compares the result with std::sort.
// Prints the first failing input to stderr.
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
        if (actual != expected) {
            std::cerr << "\nSelf-check failed for input:";
            for (int num : input) {
                std::cerr << ' ' << num;
            }
            std::cerr << '\n';
            return false;
        }
    }
    return true;
}
