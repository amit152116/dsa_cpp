// Sorts numbers from a small range.
// Idea: count every value, then place the values by their counts.
// Time: O(n + k) for k possible values, space: O(n + k)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Sorts values in the range [0, range)
auto counting_sort(const vector<int>& arr, int range) -> vector<int> {
    int n = arr.size();
    // count vector to store the repetition of the number
    vector<int> count(range, 0);
    for (auto i : arr) {
        count[i]++;
    }
    // add the prev element to curr index
    for (int i = 1; i < range; i++) {
        count[i] += count[i - 1];
    }
    // Sorting
    vector<int> result(n);
    for (int i = n - 1; i >= 0; i--) {
        result[--count[arr[i]]] = arr[i];
    }
    return result;
}

void self_check() {
    auto sort_digits = [](vector<int>& nums) {
        nums = counting_sort(nums, 10);
    };
    sorts_correctly(sort_digits, 0, 9);
}

void demo() {
    srand(time(nullptr));
    vector<int> arr(50);
    int n = arr.size();
    // Generating the Random numbers in range(0,9)
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 10;
    }
    vector<int> result = counting_sort(arr, 10);
    for (auto i : result) {
        put(i, ' ');
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
