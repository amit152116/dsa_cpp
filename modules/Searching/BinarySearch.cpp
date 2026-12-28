#include "utils/check.hpp"

#include <iostream>
#include <random>
#include <vector>
using namespace std;

auto binary_search(vector<int> nums, int target) -> int {
    int start = 0;
    int end = nums.size() - 1;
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

void self_check() {
    check_equal(binary_search({}, 1), -1, "empty array");

    mt19937 generator(42);
    for (int size = 1; size <= 50; size++) {
        vector<int> arr(size);
        for (auto& num : arr) {
            num = generator() % 60;
        }
        sort(arr.begin(), arr.end());
        for (int target = -1; target <= 60; target++) {
            int idx = binary_search(arr, target);
            bool found = idx != -1 && arr[idx] == target;
            bool exists = count(arr.begin(), arr.end(), target) > 0;
            check_equal(found, exists,
                        fmt::format("search {} in {}", target, arr));
        }
    }
}

auto main() -> int {
    vector<int> arr = {1, 2, 3, 4, 5, 6, 10, 50, 64, 85, 97, 234, 674};
    int target = 234;
    cout << binary_search(arr, target) << '\n';

    self_check();
    return check_result();
}
