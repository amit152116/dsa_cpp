// Insertion sort that finds the position with binary search.
// Idea: fewer comparisons, but as many moves as insertion sort.
// Time: O(n^2), space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include <vector>

using namespace std;

auto binary_search(vector<int> nums, int target, int start, int end) -> int {
    while (start <= end) {
        int mid = start + (end - start) / 2;
        if (nums[mid] == target) { return mid; }
        if (target > nums[mid]) {
            start = mid + 1;
        } else {
            end = mid - 1;
        }
    }
    return start;
}

// Returns the number of shifts
auto insertion_binary_sort(vector<int>& arr) -> int {
    int n = arr.size();
    int count = 0;
    for (int i = 1; i < n; i++) {
        int j = i - 1;
        int key = arr[i];
        int loc = binary_search(arr, key, 0, j);
        while (j >= loc) {
            arr[j + 1] = arr[j];
            j--;
            count++;
        }
        arr[j + 1] = key;
    }
    return count;
}

void self_check() { sorts_correctly(insertion_binary_sort); }

void demo() {
    int n = 1000;
    mt19937 generator(42);
    auto arr = random_numbers({.max = 1000})(n, generator);
    int count = insertion_binary_sort(arr);
    for (auto i : arr) {
        put(i, ' ');
    }
    print("\nNo of swap required :", count);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
