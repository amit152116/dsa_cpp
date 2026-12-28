// Sorts by splitting the array in halves, sorting both and merging them.
// Idea: merging two sorted halves only needs one walk through them.
// Time: O(n log n), space: O(n)
//
// Applications:
//   - Linked lists: the merge needs no extra space there, because nodes can be
//     inserted in the middle in O(1).
//   - Counting inversions
//   - External sorting
//
// Drawbacks:
//   - Slower than other algorithms for small arrays
//   - Needs O(n) memory for the temporary array
//   - Does all steps even if the array is already sorted

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include <vector>

using namespace std;

int g_swaps = 0;

void merge(vector<int>& arr, int start, int mid, int end) {
    vector<int> brr;
    int i = start;
    int j = mid + 1;
    while (i <= mid && j <= end) {
        if (arr[i] <= arr[j]) {
            brr.push_back(arr[i]);
            i++;
        } else {
            brr.push_back(arr[j]);
            j++;
        }
        g_swaps++;
    }
    while (i <= mid) {
        brr.push_back(arr[i]);
        i++;
    }
    while (j <= end) {
        brr.push_back(arr[j]);
        j++;
    }
    for (int k = start; k <= end; k++) {
        arr[k] = brr[k - start];
    }
}

void merge_sort(vector<int>& arr, int start, int end) {
    if (start < end) {
        int mid = start + (end - start) / 2;
        merge_sort(arr, start, mid);
        merge_sort(arr, mid + 1, end);
        merge(arr, start, mid, end);
    }
}

void self_check() {
    auto sort_all = [](vector<int>& nums) {
        merge_sort(nums, 0, static_cast<int>(nums.size()) - 1);
    };
    sorts_correctly(sort_all);
}

void demo() {
    int n = 1000;
    auto arr = generate_random_nums(n, 42, 1000);
    print("Size :", n);
    int start = 0;
    int end = n - 1;
    merge_sort(arr, start, end);

    for (int i = 0; i < n; i++) {
        put(arr[i], ' ');
    }
    print("\nNo. of swaps :", g_swaps);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
