// Sorts by splitting around a random pivot.
// Idea: put smaller elements to the left and larger ones to the right, then
// sort both sides.
// Time: O(n log n) on average, O(n^2) in the worst case
// Space: O(log n) on average

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;
int g_swaps = 0;

auto partition(vector<int>& arr, int start, int end) -> int {
    int i = start - 1;
    int pivot = arr[end];
    for (int j = start; j < end; j++) {
        if (arr[j] < pivot) {
            i++;
            swap(arr[i], arr[j]);
            g_swaps++;
        }
    }
    swap(arr[i + 1], arr[end]);
    g_swaps++;
    return i + 1;
}

void quick_sort(vector<int>& arr, int start, int end) {
    if (start < end) {
        int random = start + rand() % (end - start + 1);
        swap(arr[end], arr[random]);
        g_swaps++;
        int pivot = partition(arr, start, end);

        quick_sort(arr, start, pivot - 1);
        quick_sort(arr, pivot + 1, end);
    }
}

void self_check() {
    auto sort_all = [](vector<int>& nums) {
        quick_sort(nums, 0, static_cast<int>(nums.size()) - 1);
    };
    sorts_correctly(sort_all);
}

void demo() {
    vector<int> arr = {
        375, 274, 339, 471, 239, 187, 176, 15,  71,  116, 296, 355, 491,
        81,  85,  329, 195, 253, 11,  3,   174, 48,  84,  395, 261, 224,
        23,  466, 345, 272, 492, 489, 243, 257, 60,  11,  87,  44,  400,
        64,  156, 473, 175, 343, 15,  345, 412, 16,  407, 85,  438, 175,
        306, 356, 197, 422, 476, 109, 482, 204, 207, 434, 60,  409, 131,
        112, 111, 63,  129, 121, 137, 398, 494, 383, 387, 110, 177, 349,
        409, 208, 493, 100, 424, 421, 329, 103, 76,  87,  291, 178, 317,
        221, 412, 360, 259, 90,  147, 447, 149, 153};
    int end = arr.size() - 1;
    print("Size :", end + 1);
    int start = 0;
    quick_sort(arr, start, end);
    for (auto i : arr) {
        put(i, ' ');
    }
    print("\nNo.of swaps :", g_swaps);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
