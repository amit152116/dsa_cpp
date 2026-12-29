#pragma once

#include "benchmark.hpp"

#include "bits/stdc++.h"
#include <cstdint>

constexpr int kMax = INT32_MAX;
constexpr std::string_view kFilename = "random_numbers.txt";

struct Range {
    int min = 0;
    int max = kMax;
};

inline auto generate_random_nums(int n, int seed = 0,
                                 Range range = Range{}) -> std::vector<int> {
    std::vector<int> arr(n);
    {
        Benchmark bench("Generate Random Numbers");

        // If seed == 0, use random_device for "true random"
        // Otherwise, use the provided seed for reproducibility
        std::mt19937 generator(seed == 0 ? std::random_device{}() : seed);

        std::uniform_int_distribution<int> distribution(range.min, range.max);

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
