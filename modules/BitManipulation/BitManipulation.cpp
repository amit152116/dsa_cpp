// Three uses of bits: powers of two, all subsets, and the single number among
// repeated ones.
// Idea: n & (n - 1) clears the lowest set bit. The bits of a counter select the
// elements of a subset. Bits of repeated numbers add up to a multiple of k.
// Time: O(1), O(n * 2^n) for the subsets, O(n) for the single number
// Space: O(1) without the result

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// https://www.hackerearth.com/practice/basic-programming/bit-manipulation/basics-of-bit-manipulation/tutorial/
auto is_power_of_two(int n) -> bool { return n > 0 && (n & (n - 1)) == 0; }

// All possible subsets of a set
auto subsets(const vector<int>& arr) -> vector<vector<int>> {
    int n = arr.size();
    vector<vector<int>> result(1 << n);
    for (int i = 0; i < 1 << n; i++) {
        for (int j = 0; j < n; j++) {
            if (i & (1 << j)) { result[i].push_back(arr[j]); }
        }
    }
    return result;
}

// Finds the element that appears once, while all others appear k times
auto single_number(const vector<int>& arr, int k) -> int {
    uint32_t number = 0;
    for (int i = 0; i < 32; i++) {
        int bits = 0;
        for (int element : arr) {
            bits += static_cast<uint32_t>(element) >> i & 1;
        }
        if (bits % k != 0) { number |= uint32_t{1} << i; }
    }
    return static_cast<int>(number);
}

void self_check() {
    set<int> powers;
    for (int i = 0; i < 31; i++) {
        powers.insert(1 << i);
        check_equal(is_power_of_two(1 << i), true, fmt::format("2^{}", i));
    }
    for (int n = -100; n <= 5000; n++) {
        check_equal(is_power_of_two(n), powers.contains(n),
                    fmt::format("{} is a power of two", n));
    }

    for (int n = 0; n <= 8; n++) {
        vector<int> arr(n);
        iota(arr.begin(), arr.end(), 1);
        auto all = subsets(arr);
        set<vector<int>> distinct(all.begin(), all.end());
        check_equal(distinct.size(), size_t{1} << n,
                    fmt::format("subsets of {} elements", n));
    }

    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int k = 2 + generator() % 4;
        set<int> numbers;
        while (numbers.size() < 4) {
            numbers.insert(static_cast<int>(generator()) >> generator() % 32);
            if (numbers.size() == 2 && i % 2 == 0) { break; }
        }
        vector<int> arr;
        for (int number : numbers) {
            arr.insert(arr.end(), k, number);
        }
        int single = arr[0];
        arr.erase(arr.begin(), arr.begin() + k - 1);  // leaves one of them
        shuffle(arr.begin(), arr.end(), generator);
        check_equal(single_number(arr, k), single,
                    fmt::format("single number of {}, k = {}", arr, k));
    }
}

void demo() {
    if (is_power_of_two(256)) { print("Given no is power of 2"); }
    for (const auto& subset : subsets({1, 2, 3, 4})) {
        print(fmt::join(subset, " "));
    }
    print(single_number({1, 2, 1, 2, 1, 2, 4, 4, 4, 6}, 3));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
