#include <iostream>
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

auto main() -> int {
    vector<int> arr = {1, 2, 3, 4, 5, 6, 10, 50, 64, 85, 97, 234, 674};
    int target = 234;
    cout << binary_search(arr, target);
}
