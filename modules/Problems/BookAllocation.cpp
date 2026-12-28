#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

auto possible(vector<int> arr, int n, int m, int max) -> bool {
    int students = 1;
    int cur_sum = 0;
    for (int i = 0; i < n; i++) {
        if (arr[i] > max) { return false; }
        if (arr[i] + cur_sum > max) {
            students++;
            cur_sum = arr[i];
            if (students > m) { return false; }
        } else {
            cur_sum += arr[i];
        }
    }
    return true;
}

auto main() -> int {
    vector<int> books = {12, 34, 67, 90, 39};
    int students = 3;
    int n = books.size();
    int sum = 0;
    int result = 0;
    for (int i = 0; i < n; i++) {
        sum += books[i];
    }

    int start = 0;
    int end = sum;
    while (start <= end) {
        int mid = start + (end - start) / 2;

        if (possible(books, n, students, mid)) {
            result = mid;
            end = mid - 1;
        } else {
            start = mid + 1;
        }
    }
    print("Max Pages one Student get :", result);
    return 0;
}