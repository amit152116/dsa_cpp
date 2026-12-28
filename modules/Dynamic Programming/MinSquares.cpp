#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

// Min no. of squares whose sum equal to given No.
auto min_square(int x, vector<int>& arr) -> int {
    if (arr[x] != INT_MAX) { return arr[x]; }

    for (int i = 1; i * i <= x; i++) {
        arr[x] = min(arr[x], 1 + min_square(x - i * i, arr));
    }
    return arr[x];
}

auto main() -> int {
    int x = 51;
    vector<int> arr = vector<int>(x + 1, INT_MAX);
    arr[0] = 0;
    arr[1] = 1;
    arr[2] = 2;
    arr[3] = 3;
    // Recursive Approach
    print(min_square(x, arr));

    // Iterative Approach
    for (int i = 0; i * i <= x; i++) {
        for (int j = 0; i * i + j <= x; j++) {
            arr[i * i + j] = min(arr[i * i + j], 1 + arr[j]);
        }
    }
    print(arr[x]);

    return 0;
}
