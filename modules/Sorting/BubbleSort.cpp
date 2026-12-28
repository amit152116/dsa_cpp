#include "utils/check.hpp"
#include "utils/randomNumbers.hpp"

#include <iostream>
#include <vector>

using namespace std;

/*
 *               Worst & Average Case Time Complexity : O(n^2)
 *               Best Case Time Complexity : O(n)
 *               Auxiliary Space: O(1)
 */

// Returns the number of swaps
auto bubble_sort(vector<int>& arr) -> int {
    int n = arr.size();
    int count = 0;
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                swap(arr[j], arr[j + 1]);
                count++;
            }
        }
    }
    return count;
}

auto main() -> int {
    int n = 1000;
    auto arr = generate_random_nums(n, 42, 1000);
    int count = bubble_sort(arr);
    cout << "No of swaps required : " << count << '\n';
    for (int i = 0; i < n; i++) {
        if (i % 5 == 0) { cout << '\n'; }
        cout << arr[i] << "\t";
    }
    return sorts_correctly(bubble_sort) ? 0 : 1;
}
