// Sorts by inserting each element into the sorted part before it.
// Idea: shift larger elements one place to the right to make room.
// Time: O(n^2), O(n) if already sorted, space: O(1)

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
    auto arr = generate_random_nums(n, 42, Range{.max = 1000});
    int count = insertion_sort(arr);
    for (auto i : arr) {
        put(i, ' ');
    }
    print("\nNo of swap required :", count);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
