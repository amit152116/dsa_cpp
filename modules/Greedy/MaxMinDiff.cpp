#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

// Question : Divide the array into n/2 & Find max and
//              min of difference between two array.

auto main() -> int {
    FAST;

    vector<int> arr = {2, -1, 5, 10, 20, -3};
    int n = arr.size();
    sort(arr.begin(), arr.end());

    int max = 0;
    int min = 0;

    for (int i = 0; i < n / 2; i++) {
        max += (arr[i + n / 2] - arr[i]);
        min += (arr[2 * i + 1] - arr[2 * i]);
    }
    print("MAX Differnece :", max);
    print("MIN Diffrence :", min);
    return 0;
}