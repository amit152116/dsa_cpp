#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include <bits/stdc++.h>

using namespace std;

/*
                           ------    SELECTION SORT   ------
                The selection sort algorithm sorts an array by repeatedly
finding the minimum element from unsorted part and putting it at the beginning.
*               Time Complexity : O(n^2)
*               Auxiliary Space: O(1)
?               It can be useful when memory write is a costly operation
*/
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

auto main() -> int {
    int n = 1000;
    auto arr = generate_random_nums(n, 42, 1000);
    print(n);

    int count = selection_sort(arr);
    print("No of swaps required :", count);
    for (int i = 0; i < n; i++) {
        put(arr[i], ',');
    }
    return sorts_correctly(selection_sort) ? 0 : 1;
}
