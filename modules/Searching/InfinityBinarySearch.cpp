// Finds a value in a sorted array of unknown size.
// Idea: double the range until it reaches the value, then use binary search.
// Time: O(log p) for position p, space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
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
    return -1;
}

auto findpos(vector<int> arr, int target) -> int {
    // A real array ends, so never look past its last element
    int last = static_cast<int>(arr.size()) - 1;
    int lo = 0;
    int hi = min(1, last);
    while (hi < last && arr[hi] < target) {
        lo = hi;
        hi = min(2 * hi, last);
    }
    return binary_search(arr, target, lo, hi);
}

void self_check() {
    mt19937 generator(42);
    for (int size = 1; size <= 50; size++) {
        vector<int> arr(size);
        for (auto& num : arr) {
            num = generator() % 60;
        }
        sort(arr.begin(), arr.end());
        for (int target = -1; target <= 60; target++) {
            int idx = findpos(arr, target);
            bool found = idx >= 0 && idx < size && arr[idx] == target;
            bool exists = count(arr.begin(), arr.end(), target) > 0;
            check_equal(found, exists,
                        fmt::format("search {} in {}", target, arr));
        }
    }
}

void demo() {
    vector<int> arr = {
        3,   11,  11,  15,  15,  16,  23,  44,  48,  60,  60,  63,  64,
        71,  76,  81,  84,  85,  85,  87,  87,  90,  100, 103, 109, 110,
        111, 112, 116, 121, 129, 131, 137, 147, 149, 153, 156, 174, 175,
        175, 176, 177, 178, 187, 195, 197, 204, 207, 208, 221, 224, 239,
        243, 253, 257, 259, 261, 272, 274, 291, 296, 306, 317, 329, 329,
        339, 343, 345, 345, 349, 355, 356, 360, 375, 383, 387, 395, 398,
        400, 407, 409, 409, 412, 412, 421, 422, 424, 434, 438, 447, 466,
        471, 473, 476, 482, 489, 491, 492, 493, 494};
    int target = 197;
    print(findpos(arr, target));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
