/*
 *               Worst & Average Case Time Complexity : O(n^2)
 *               Best Case Time Complexity : O(n)
 *               Auxiliary Space: O(1)
 */

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include <vector>

using namespace std;

// Returns the number of swaps
auto bubble_sort(vector<int>& arr) -> int {
    int n = arr.size();
    int count = 0;
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                swap(arr[j], arr[j + 1]);
                count++;
                swapped = true;
            }
        }
        if (!swapped) { break; }  // already sorted, O(n) in the best case
    }
    return count;
}

void self_check() { sorts_correctly(bubble_sort); }

void demo() {
    int n = 1000;
    mt19937 generator(42);
    auto arr = random_numbers({.max = 1000})(n, generator);
    int count = bubble_sort(arr);
    print("No of swaps required :", count);
    for (int i = 0; i < n; i++) {
        if (i % 5 == 0) { print(); }
        put(arr[i], '\t');
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
