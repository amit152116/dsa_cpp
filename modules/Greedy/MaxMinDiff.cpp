// Largest and smallest sum of pair differences.
// Idea: sort. Neighbors give the smallest sum, and pairs of a small and a large
// half give the largest.
// Time: O(n log n), space: O(log n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Question : Divide the array into two halves of n/2 numbers and pair each
// number
//              of one half with one of the other. Find the max and min sum of
//              the differences. n must be even.
auto max_min_diff(vector<int> arr) -> pair<int, int> {
    int n = arr.size();
    sort(arr.begin(), arr.end());
    int max = 0;
    int min = 0;
    for (int i = 0; i < n / 2; i++) {
        max += (arr[i + n / 2] - arr[i]);
        min += (arr[2 * i + 1] - arr[2 * i]);
    }
    return {max, min};
}

// Tries every order and pairs neighbors
auto brute_force(vector<int> arr) -> pair<int, int> {
    sort(arr.begin(), arr.end());
    int largest = 0;
    int smallest = INT_MAX;
    do {
        int sum = 0;
        for (size_t i = 0; i < arr.size(); i += 2) {
            sum += abs(arr[i] - arr[i + 1]);
        }
        largest = max(largest, sum);
        smallest = min(smallest, sum);
    } while (next_permutation(arr.begin(), arr.end()));
    return {largest, smallest};
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 300; i++) {
        vector<int> arr(2 * (generator() % 4));
        for (auto& num : arr) {
            num = static_cast<int>(generator() % 40) - 20;
        }
        check_equal(max_min_diff(arr), brute_force(arr),
                    fmt::format("max and min of {}", arr));
    }
}

void demo() {
    auto [max, min] = max_min_diff({2, -1, 5, 10, 20, -3});
    print("MAX Difference :", max);
    print("MIN Difference :", min);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
