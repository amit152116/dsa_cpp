#include "utils/randomNumbers.hpp"

#include <iostream>
#include <vector>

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
    return start;
}

auto main() -> int {
    int n = 1000;
    auto arr = generate_random_nums(n, 42, 1000);
    int count = 0;
    for (int i = 1; i < n; i++) {
        int j = i - 1;
        int key = arr[i];
        int loc = binary_search(arr, key, 0, j);
        while (j >= loc) {
            arr[j + 1] = arr[j];
            j--;
            count++;
        }
        arr[j + 1] = key;
    }
    for (auto i : arr) {
        cout << i << ' ';
    }
    cout << "\nNo of swap required : " << count << '\n';
    return 0;
}
