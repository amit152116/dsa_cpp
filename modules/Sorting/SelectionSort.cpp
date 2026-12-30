/*
                           ------    SELECTION SORT   ------
                The selection sort algorithm sorts an array by repeatedly
finding the minimum element from unsorted part and putting it at the beginning.
*               Time Complexity : O(n^2)
*               Auxiliary Space: O(1)
?               It can be useful when memory write is a costly operation
*/

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include <bits/stdc++.h>

using namespace std;

// Returns the number of swaps
auto selection_sort(vector<int>& arr) -> int {
    int n = arr.size();
    int count = 0;
    for (int i = 0; i < n - 1; i++) {
        int min_idx = i;
        for (int j = i + 1; j < n; j++) {
            if (arr[j] < arr[min_idx]) { min_idx = j; }
        }
        if (i != min_idx) {
            swap(arr[i], arr[min_idx]);
            count++;
        }
    }
    return count;
}

void self_check() { sorts_correctly(selection_sort); }

void demo() {
    int n = 1000;
    mt19937 generator(42);
    auto arr = random_numbers({.max = 1000})(n, generator);
    print(n);

    int count = selection_sort(arr);
    print("No of swaps required :", count);
    for (int i = 0; i < n; i++) {
        put(arr[i], ',');
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
