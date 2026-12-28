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

auto main() -> int {
    int n = 1000;
    auto arr = generate_random_nums(n, 42, 1000);
    int count = insertion_sort(arr);
    for (auto i : arr) {
        put(i, ' ');
    }
    print("\nNo of swap required :", count);
    return sorts_correctly(insertion_sort) ? 0 : 1;
}
