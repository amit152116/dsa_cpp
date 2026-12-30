#pragma once

#include <algorithm>
#include <random>
#include <vector>

// Both ends are included
struct Range {
    int min = 0;
    int max = 999'999;
};

// These functions return a maker: a function that gets a size and a generator
// and returns that many numbers. For a Benchmark, see utils/benchmark.hpp:
//     {"random", random_numbers()}, {"small", random_numbers({.max = 25})}
//
// For one array, call the maker yourself. The same seed gives the same numbers:
//     mt19937 generator(42);
//     auto arr = random_numbers({.max = 25})(20, generator);
inline auto random_numbers(Range range = {}) {
    return [range](int n, std::mt19937& generator) -> std::vector<int> {
        std::uniform_int_distribution<int> distribution(range.min, range.max);
        std::vector<int> numbers(static_cast<size_t>(n));
        for (int& number : numbers) {
            number = distribution(generator);
        }
        return numbers;
    };
}

// The numbers of random_numbers() in rising order
inline auto sorted_numbers(Range range = {}) {
    return [range](int n, std::mt19937& generator) -> std::vector<int> {
        auto numbers = random_numbers(range)(n, generator);
        std::sort(numbers.begin(), numbers.end());
        return numbers;
    };
}

// The numbers of random_numbers() in falling order
inline auto reversed_numbers(Range range = {}) {
    return [range](int n, std::mt19937& generator) -> std::vector<int> {
        auto numbers = sorted_numbers(range)(n, generator);
        std::reverse(numbers.begin(), numbers.end());
        return numbers;
    };
}
