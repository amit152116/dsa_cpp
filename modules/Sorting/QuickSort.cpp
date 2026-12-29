// Sorts by splitting around a random pivot.
// Idea: put smaller elements to the left and larger ones to the right, then
// sort both sides.
// Time: O(n log n) on average, O(n^2) in the worst case
// Space: O(log n) on average

#include "utils/check.hpp"
#include "utils/trace.hpp"

#include <bits/stdc++.h>
using namespace std;

template <typename T>
auto partition(vector<T>& arr, int start, int end) -> int {
    int i = start - 1;
    T pivot = arr[end];
    for (int j = start; j < end; j++) {
        if (arr[j] < pivot) {
            i++;
            swap(arr[i], arr[j]);
        }
    }
    swap(arr[i + 1], arr[end]);
    return i + 1;
}

template <typename T>
void quick_sort(vector<T>& arr, int start, int end) {
    if (start < end) {
        int random = start + rand() % (end - start + 1);
        swap(arr[end], arr[random]);
        int pivot = partition(arr, start, end);

        quick_sort(arr, start, pivot - 1);
        quick_sort(arr, pivot + 1, end);
    }
}

void self_check() {
    auto sort_all = [](auto& nums) {
        quick_sort(nums, 0, static_cast<int>(nums.size()) - 1);
    };
    sorts_correctly(sort_all);
    traces_correctly(sort_all);
}

void demo() {
    replay(vector<int>{9, 4, 12, 1, 7, 3, 11, 6, 2, 10, 5, 8}, [](auto& arr) {
        quick_sort(arr, 0, static_cast<int>(arr.size()) - 1);
    });
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
