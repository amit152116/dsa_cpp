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
#include "utils/trace.hpp"

#include <vector>

using namespace std;

template <typename T>
void merge(vector<T>& arr, int start, int mid, int end) {
    vector<T> brr;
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

template <typename T>
void merge_sort(vector<T>& arr, int start, int end) {
    if (start < end) {
        int mid = start + (end - start) / 2;
        merge_sort(arr, start, mid);
        merge_sort(arr, mid + 1, end);
        merge(arr, start, mid, end);
    }
}

void self_check() {
    auto sort_all = [](auto& nums) {
        merge_sort(nums, 0, static_cast<int>(nums.size()) - 1);
    };
    sorts_correctly(sort_all);
    traces_correctly(sort_all);
}

void demo() {
    int n = 20;
    mt19937 generator(42);
    auto input = random_numbers({.max = 25})(n, generator);
    print("Size of the array  :", n);
    replay(input, [](auto& arr) {
        merge_sort(arr, 0, static_cast<int>(arr.size()) - 1);
    });
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
