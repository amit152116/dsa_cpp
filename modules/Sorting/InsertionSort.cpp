// Sorts by inserting each element into the sorted part before it.
// Idea: shift larger elements one place to the right to make room.
// Time: O(n^2), O(n) if already sorted, space: O(1)

#include "utils/benchmark.hpp"
#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include <bits/stdc++.h>
using namespace std;

// Returns the number of shifts
auto insertion_sort(vector<int>& arr) -> int {
    int n = arr.size();
    int count = 0;
    for (int i = 1; i < n; i++) {
        int j = i - 1;
        int key = arr[i];
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
            count++;
        }
        arr[j + 1] = key;
    }
    return count;
}

void self_check() { sorts_correctly(insertion_sort); }

void demo() {
    int n = 1000;
    mt19937 generator(42);
    auto arr = random_numbers({.max = 1000})(n, generator);
    int count = insertion_sort(arr);
    for (auto i : arr) {
        put(i, ' ');
    }
    print("\nNo of swap required :", count);

    // Why it beats std::sort on small arrays: it executes more instructions,
    // but the processor guesses wrong less often
    Benchmark<vector<int>> benchmark;
    benchmark.add("insertion", [](auto& nums) { return insertion_sort(nums); });
    benchmark.add("std::sort",
                  [](auto& nums) { sort(nums.begin(), nums.end()); });
    put('\n');
    print(benchmark.counters(
        64, {
                {"random", random_numbers()},
                {"sorted", sorted_numbers()}
    }));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
